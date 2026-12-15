// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexIA.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// La consigne, la lecture d'une reponse, et la session (voir NkTexIA.h). Les mots de la
// consigne sont REGLES SUR LE MODELE LE PLUS FAIBLE (llama3.2:3b) : des verbes qui font une
// chose entiere, des exemples plutot que des explications.

#include "NKTexture/NkTexIA.h"

#include "NKCore/Text/NkSnprintf.h"

namespace nkentseu {
	namespace textures {

		namespace {
			bool sSansRetour = false;

			bool Est(const char *a, const char *b) {
				while (*a && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}
			bool Commence(const char *s, const char *d) {
				while (*d && *s == *d) {
					++s;
					++d;
				}
				return !*d;
			}
			const char *Cherche(const char *s, const char *m) {
				for (; *s; ++s)
					if (Commence(s, m))
						return s;
				return nullptr;
			}
			bool Blanc(char c) {
				return c == ' ' || c == '\t' || c == '\r';
			}
			/// Le premier mot, sans le deux-points qu'un modele y colle (« variante: lumiere=2 »).
			NkString PremierMot(const char *s, const char **suite = nullptr) {
				NkString m;
				while (Blanc(*s))
					++s;
				while (*s && !Blanc(*s) && *s != ':')
					m.Append(*s++);
				while (*s == ':' || Blanc(*s))
					++s;
				if (suite)
					*suite = s;
				return m;
			}
			void Ligne(NkString &o, const char *a, const char *b = "", const char *c = "", const char *d = "", const char *e = "") {
				const char *const t[] = {a, b, c, d, e};
				for (const char *x : t)
					o.Append(x);
				o.Append('\n');
			}
			bool Vierge(const NkTexDocument &d) {
				return d.Graphe().NodeCount() <= 1;
			}
			/// Les types, en peu de mots : « bruit() echelle_x echelle_y octaves graine ».
			void TypesCourts(NkString &o) {
				for (uint32 i = 0; i < NkTexNatureCount(); ++i) {
					const NkTexNature &n = NkTexNatureAt(i);
					if (Est(n.cle, "sortie"))
						continue;
					o.Append(n.cle);
					if (n.nEntrees) {
						o.Append(" (entrees");
						for (uint32 k = 0; k < n.nEntrees; ++k) {
							o.Append(" ");
							o.Append(n.entrees[k].nom);
						}
						o.Append(")");
					}
					for (uint32 k = 0; k < n.nReglages; ++k) {
						o.Append(k ? " " : " : ");
						o.Append(n.reglages[k].nom);
						if (n.reglages[k].genre == NkTexGenre::NK_CHOIX) {
							o.Append("=");
							o.Append(n.reglages[k].texte);
						}
					}
					o.Append("\n");
				}
			}
			/// Les verbes qui ne changent pas l'image : les seuls dont on n'attend rien a voir.
			bool SansImage(const char *v) {
				static const char *const k[] = {"grouper", "degrouper", "renommer", "placer", "ranger", "titre", "taille", "tuile", "annuler", "retablir", "exporter", "appliquer", "apercu"};
				for (const char *x : k)
					if (Est(v, x))
						return true;
				return false;
			}
			bool Question(const char *v) {
				static const char *const k[] = {"lire", "noeuds", "decrire", "erreurs", "mesurer", "modeles"};
				for (const char *x : k)
					if (Est(v, x))
						return true;
				return false;
			}
			float32 Ecart(const NkTexImage &a, const NkTexImage &b) {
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

		void NkTexMutationIASansRetour(bool actif) {
			sSansRetour = actif;
		}

		const NkTexModele *NkTexModeleProche(const char *phrase) {
			const NkString p = NkTexNormalise(phrase);
			const NkTexModele *mieux = nullptr;
			uint32 points = 0;
			for (uint32 i = 0; i < NkTexModeleCount(); ++i) {
				const NkTexModele &m = NkTexModeleAt(i);
				uint32 n = 0;
				NkString mot;
				for (const char *s = p.CStr();; ++s) {
					if ((*s >= 'a' && *s <= 'z') || *s == '_') {
						mot.Append(*s);
						continue;
					}
					for (int32 tour = 0; tour < 2 && mot.Length() > 2; ++tour) { // le mot, puis sans son pluriel
						if (tour) {
							const char f = mot[mot.Length() - 1];
							if (f != 's' && f != 'x')
								break;
							mot = NkString(mot.CStr(), mot.Length() - 1);
						}
						NkString liste(m.cle);
						liste.Append("|");
						liste.Append(m.motsCles);
						NkString un;
						bool vu = false;
						for (const char *q = liste.CStr();; ++q) {
							if (*q && *q != '|') {
								un.Append(*q);
								continue;
							}
							vu = vu || un == mot;
							un = NkString();
							if (!*q)
								break;
						}
						if (vu) {
							++n;
							break;
						}
					}
					mot = NkString();
					if (!*s)
						break;
				}
				if (n > points) {
					points = n;
					mieux = &m;
				}
			}
			return mieux;
		}

		uint32 NkTexIALire(const NkTexDocument &doc, const char *reponse, NkVector<NkString> &lignes, NkString &prose) {
			lignes.Clear();
			for (const char *p = reponse ? reponse : ""; *p;) {
				// ── la ligne, sans l'habillage d'un modele ──
				NkString l;
				bool cite = false;
				while (Blanc(*p))
					++p;
				for (; *p && *p != '\n'; ++p) {
					if (*p == '`' || (*p == '*' && !cite)) // du gras, une puce : jamais une commande
						continue;
					if (Commence(p, "\xE2\x80\x9C") || Commence(p, "\xE2\x80\x9D")) { // guillemets courbes
						l.Append('"');
						cite = !cite;
						p += 2;
						continue;
					}
					if (*p == '"')
						cite = !cite;
					if (!cite) {
						if (Commence(p, " (") || Commence(p, " # ") || Commence(p, " // ") || Commence(p, " - ") || Commence(p, " \xE2\x80\x94") || Commence(p, " \xE2\x80\x93")) {
							while (*p && *p != '\n') // un commentaire jusqu'au bout de la ligne
								++p;
							break;
						}
						if (*p == ';' && NkTexVerbe(PremierMot(p + 1).CStr())) // deux commandes sur une ligne
							break;
					}
					l.Append(*p);
				}
				if (*p)
					++p;
				const char *s = l.CStr();
				for (;;) { // puces, numeros, invite
					while (Blanc(*s) || *s == '>' || *s == '\xE2' || ((*s == '-' || *s == '+') && Blanc(s[1])))
						s += *s == '\xE2' ? 3 : 1;
					const char *c = s;
					while (*c >= '0' && *c <= '9')
						++c;
					if (c == s || (*c != '.' && *c != ')') || !Blanc(c[1]))
						break;
					s = c + 1;
				}
				NkString t(s);
				while (t.Length()) {
					const char f = t[t.Length() - 1];
					if (!Blanc(f) && f != '.' && f != ',' && f != ';' && f != ':')
						break;
					t = NkString(t.CStr(), t.Length() - 1);
				}
				if (t.Empty())
					continue;

				// ── est-ce une commande ? ──
				const char *suite = nullptr;
				const NkString mot = PremierMot(t.CStr(), &suite);
				const char *verbe = NkTexVerbe(mot.CStr());
				const bool egal = Cherche(t.CStr(), "=") != nullptr, fleche = Cherche(t.CStr(), "->") || Cherche(t.CStr(), "\xE2\x86\x92");
				NkString cmd;
				if (verbe) {
					uint32 mots = 0;
					bool chiffre = false;
					for (const char *q = suite; *q; ++q) {
						mots += (Blanc(*q) && !Blanc(q[1])) ? 1u : 0u;
						chiffre = chiffre || (*q >= '0' && *q <= '9') || *q == '#';
					}
					if (!egal && !fleche && !chiffre && mots >= 5) { // « Ajouter de la mousse dans les creux du mur »
						Ligne(prose, t.CStr());
						continue;
					}
					cmd = NkString(verbe);
					cmd.Append(" ");
					cmd.Append(suite);
				} else if (fleche) {
					cmd = NkString("relier ");
					cmd.Append(t);
				} else if (egal) {
					NkString tete;
					for (const char *q = mot.CStr(); *q && *q != '.' && *q != '='; ++q)
						tete.Append(*q);
					const bool cle = mot.CStr()[tete.Length()] == '='; // « echelle=2 », et non « bruit1.echelle=2 »
					if (cle && lignes.Size()) { // la suite de la commande d'avant, coupee en lignes
						lignes[lignes.Size() - 1].Append(" ");
						lignes[lignes.Size() - 1].Append(t);
						continue;
					}
					if (cle)
						cmd = NkString("variante ");
					else if (doc.Trouve(tete.CStr()) != graph::NK_NODE_INVALID)
						cmd = NkString("regler ");
					else if (NkTexTrouveNature(mot.CStr()))
						cmd = NkString("ajouter ");
					cmd.Append(t);
				} else {
					Ligne(prose, t.CStr());
					continue;
				}
				bool redite = false; // un petit modele tourne parfois en boucle
				for (usize k = 0; k < lignes.Size(); ++k)
					redite = redite || lignes[k] == cmd;
				if (!redite)
					lignes.PushBack(cmd);
			}
			return (uint32)lignes.Size();
		}

		void NkTexIADecrire(const NkTexDocument &doc, NkString &o, const char *demande, bool compte) {
			const graph::NkNodeGraph &g = doc.Graphe();
			const NkString dite = NkTexNormalise(demande ? demande : "");
			uint32 vivants = 0;
			for (uint32 i = 0; i < g.RawNodeCount(); ++i)
				vivants += g.RawNodeAt(i) && g.RawNodeAt(i)->alive ? 1u : 0u;
			const bool bref = demande && vivants > 8;
			NkString autres;
			uint32 tus = 0;
			auto Groupe = [&](const graph::NkNode *n) {
				const graph::NkGraphValue *v = g.FindProp(n->id, NK_TP_GROUPE);
				return v ? NkTexNormalise(v->text.CStr()) : NkString();
			};
			/// Une couche : un groupe qui a son noeud « <groupe>_motif ».
			auto Couche = [&](const NkString &gr) {
				NkString m = gr;
				m.Append("_motif");
				return !gr.Empty() && doc.Trouve(m.CStr()) != graph::NK_NODE_INVALID;
			};
			NkVector<NkString> dites;
			for (uint32 i = 0; i < g.RawNodeCount(); ++i) {
				const graph::NkNode *n = g.RawNodeAt(i);
				const NkTexNature *nat = n && n->alive ? NkTexTrouveNature(n->type.CStr()) : nullptr;
				if (!nat)
					continue;
				const NkString gr = Groupe(n);
				if (Couche(gr)) {
					bool deja = false;
					for (usize k = 0; k < dites.Size(); ++k)
						deja = deja || dites[k] == gr;
					if (!deja) {
						dites.PushBack(gr);
						Ligne(o, gr.CStr(), " : une couche posée par-dessus (« retirer ", gr.CStr(), " » l'enlève)");
					}
					continue;
				}
				NkString nomme = NkTexNormalise(n->label.CStr()); // « lames » repond a « la lame »
				if (nomme.Length() > 3 && nomme[nomme.Length() - 1] == 's')
					nomme = NkString(nomme.CStr(), nomme.Length() - 1);
				if (bref && !Est(nat->cle, "sortie") && !Cherche(dite.CStr(), nomme.CStr())) {
					// resume : son nom et son type, rien a recopier
					++tus;
					autres.Append(autres.Empty() ? "" : ", ");
					autres.Append(n->label);
					autres.Append(" (");
					autres.Append(nat->cle);
					autres.Append(")");
					continue;
				}
				o.Append(n->label);
				o.Append(" : ");
				o.Append(nat->cle);
				for (uint32 k = 0; k < nat->nReglages; ++k)
					if (const graph::NkGraphValue *v = g.FindProp(n->id, nat->reglages[k].nom)) {
						o.Append(" ");
						o.Append(nat->reglages[k].nom);
						o.Append("=");
						o.Append(v->numbers.Size() ? NkTexEcrireNombre(v->numbers[0]) : v->text);
					}
				for (uint32 k = 0; k < nat->nEntrees; ++k) {
					const char *e = nat->entrees[k].nom;
					if (const graph::NkLink *l = g.IncomingOf(n->id, n->FindSocket(e, graph::NkSocketDir::Input))) {
						const graph::NkNode *s = g.Find(l->fromNode);
						const NkString gs = Groupe(s);
						o.Append(", ");
						o.Append(e);
						o.Append(" vient de ");
						o.Append(Couche(gs) ? gs : s->label);
					} else if (const graph::NkGraphValue *v = g.SocketDefault(n->id, e, graph::NkSocketDir::Input); v && v->IsSet()) {
						o.Append(" ");
						o.Append(e);
						o.Append("=");
						o.Append(v->numbers.Size() >= 3 ? NkTexEcrireCouleur(v->numbers.Data()) : NkTexEcrireNombre(v->numbers[0]));
					}
				}
				o.Append("\n");
			}
			char b[80];
			NkSnprintf(b, sizeof(b), "et %u autres nœuds (« noeuds » les nomme)", tus);
			if (tus)
				Ligne(o, compte ? "" : "ses autres nœuds : ", compte ? b : autres.CStr());
		}

		void NkTexIAConsigne(NkString &o) {
			Ligne(o, "Tu modifies une matière (une texture) dans un éditeur. Tu réponds SEULEMENT par des commandes, une par ligne.");
			Ligne(o, "Jamais de phrase, jamais d'explication. Fais tout ce qui est demandé, et rien d'autre.");
			Ligne(o, "");
			Ligne(o, "LES CINQ COMMANDES QUI SUFFISENT PRESQUE TOUJOURS : variante, palette, couche, retirer, annuler.");
			Ligne(o, "variante lumiere=0.5        toute la matière plus sombre (1.5 : plus claire)");
			Ligne(o, "variante brillant=0.3       plus brillant, huilé, verni, mouillé");
			Ligne(o, "variante mat=0.3            plus mat, plus sec (1 : complètement mat)");
			Ligne(o, "variante relief=2           deux fois plus de relief (0.5 : moitié moins)");
			Ligne(o, "variante taille=2           un motif deux fois plus gros, plus grossier (0.5 : deux fois plus fin)");
			Ligne(o, "variante nombre=2           deux fois plus d'éléments : lames, carreaux, pierres, fils (0.5 : moitié moins)");
			Ligne(o, "variante saturation=0.5     des couleurs plus ternes (1.5 : plus vives)");
			Ligne(o, "variante teinte=30          tourne les couleurs, de -180 à 180 degrés");
			Ligne(o, "variante graine=5           le même motif, tiré autrement");
			Ligne(o, "palette #2a1a10 #6b4428 #a57a52     de nouvelles couleurs pour la matière, de la plus sombre à la plus claire");
			Ligne(o, "couche nom motif=taches couleur=#8a4520 quantite=0.3 rugosite=0.9     pose une autre matière par-dessus : rouille, mousse, saleté, peinture, rayures");
			Ligne(o, "      motif : taches, rayures, coulures, creux (dans les fentes), aretes (sur les bords usés), grain, points, briques, carreaux, lames, damier, bandes, cellules, tissage");
			Ligne(o, "      quantite : la part couverte, de 0.01 à 1. echelle : combien de motifs sur la largeur. relief : de -1 à 1.");
			Ligne(o, "      Une couche recouvre ce qui est dessous : écris d'abord le fond, puis ce qui est posé dessus.");
			Ligne(o, "retirer nom                 enlève un nœud ou une couche");
			Ligne(o, "annuler                     défait la dernière modification");
			Ligne(o, "");
			Ligne(o, "LES AUTRES, quand la demande vise un nœud précis");
			Ligne(o, "regler nom reglage=valeur   change un réglage d'un nœud du graphe");
			Ligne(o, "relier nom -> autre.entree  branche un nœud sur un autre, ou sur sortie.couleur, sortie.rugosite, sortie.metal, sortie.hauteur");
			Ligne(o, "ajouter type nom reglage=valeur ; delier nom.entree ; remplacer nom type");
			NkString m("modele nom                  seulement si le graphe est vide. Les modèles :");
			for (uint32 i = 0; i < NkTexModeleCount(); ++i) {
				m.Append(i ? ", " : " ");
				m.Append(NkTexModeleAt(i).cle);
			}
			Ligne(o, m.CStr());
			Ligne(o, "");
			Ligne(o, "TYPES DE NŒUDS, pour ajouter et regler");
			TypesCourts(o);
		}

		namespace {
			const char *const kExGraphe = "LA MATIÈRE :\n"
										  "sortie : sortie relief=0.4, couleur vient de couleur_fil rugosite=0.8, hauteur vient de fils\n"
										  "fils : tissage fils_x=96 fils_y=96\n"
										  "creux : niveaux sortie_bas=0.6, entree vient de fils\n"
										  "couleur_fil : rampe arrets=0 #6f6350; 1 #dccfb2, entree vient de creux\n";
			/// Des exemples, donnes comme une conversation deja eue. Aucun n'est une demande du banc.
			const char *const kExemples[][2] = {
				{"plus grossier, et un peu plus foncé", "variante taille=2 lumiere=0.7"},
				{"mets de la neige dans les creux, et retourne les fils en serge", "couche neige motif=creux couleur=#eef3f7 quantite=0.35 rugosite=0.8\nregler fils armure=serge"},
				{"passe-le en vert sauge", "palette #3f4a38 #7d8c6c #b4c0a0"},
			};
			const char *const kExCreer[][3] = {
				{"Le graphe est vide. Commence par « modele carrelage », puis adapte-le avec palette, variante et couche.", "des carreaux vert d'eau, très brillants, avec un peu de poussière",
				 "modele carrelage\npalette #4f8f82 #8fc4b4\nvariante brillant=0.3\ncouche poussiere motif=taches couleur=#b8ad98 quantite=0.15 rugosite=0.9"},
				{"Le graphe est vide. Aucun modèle proche : donne le fond avec « regler sortie couleur=... », puis pose les couches.", "des galets gris posés sur du sable",
				 "regler sortie couleur=#cbb488 rugosite=0.95\ncouche galets motif=cellules couleur=#7d8084 echelle=6 rugosite=0.6 relief=0.5"},
			};
			/// « couche lames colonnes=10 » alors que « lames » est un noeud du graphe : c'est un reglage
			/// de ce noeud. Rend la commande « regler », ou rien si la ligne est bien une couche.
			NkString CoucheEnReglage(const NkTexDocument &doc, const char *ligne) {
				const char *s = nullptr;
				PremierMot(ligne, &s);
				const NkString nom = PremierMot(s ? s : "", &s);
				const graph::NkNode *n = doc.Graphe().Find(doc.Trouve(nom.CStr()));
				const NkTexNature *nat = n ? NkTexTrouveNature(n->type.CStr()) : nullptr;
				NkString o;
				if (!nat || doc.Trouve((nom + NkString("_motif")).CStr()) != graph::NK_NODE_INVALID)
					return o;
				while (s && *s) {
					NkString un;
					for (; *s == ' '; ++s) {
					}
					for (bool dedans = false; *s && (dedans || *s != ' '); ++s) {
						dedans = *s == '"' ? !dedans : dedans;
						un.Append(*s);
					}
					for (uint32 k = 0; k < nat->nReglages; ++k) {
						const NkString cle = NkString(nat->reglages[k].nom) + NkString("=");
						if (Commence(un.CStr(), cle.CStr()) && (o.Empty() || !Cherche(o.CStr(), (NkString(" ") + cle).CStr()))) {
							o.Append(o.Empty() ? "regler " : " ");
							if (o.Length() == 7u) {
								o.Append(nom);
								o.Append(" ");
							}
							o.Append(un);
						}
					}
				}
				return o;
			}
			/// La valeur de `cle=` dans une ligne, ou rien.
			NkString ValeurDe(const char *ligne, const char *cle) {
				NkString v;
				if (const char *s = Cherche(ligne, cle))
					for (s += NkString(cle).Length(); *s && *s != ' '; ++s)
						v.Append(*s);
				return v;
			}
			/// La demande parle-t-elle de ce noeud ? (au singulier comme au pluriel)
			bool Nomme(const NkString &demande, const NkString &noeud) {
				NkString n = NkTexNormalise(noeud.CStr());
				if (n.Length() > 3 && n[n.Length() - 1] == 's')
					n = NkString(n.CStr(), n.Length() - 1);
				return n.Length() > 2 && Cherche(demande.CStr(), n.CStr()) != nullptr;
			}
			/// Une couche proposee garde la couleur proposee : la demande l'a nommee, ou notre lexique la sait.
			NkString CouleurProposee(const NkString &ligne, const NkVector<NkString> &props) {
				const char *s = nullptr;
				PremierMot(ligne.CStr(), &s);
				const NkString nom = PremierMot(s ? s : ""), c = ValeurDe(ligne.CStr(), "couleur=");
				for (usize i = 0; i < props.Size() && !c.Empty(); ++i) {
					const char *q = nullptr;
					const NkString bonne = ValeurDe(props[i].CStr(), "couleur=");
					if (!Commence(props[i].CStr(), "couche ") || bonne.Empty())
						continue;
					PremierMot(props[i].CStr(), &q);
					if (!(PremierMot(q) == nom))
						continue;
					const char *ou = Cherche(ligne.CStr(), "couleur=");
					return NkString(ligne.CStr(), (usize)(ou - ligne.CStr())) + NkString("couleur=") + bonne + NkString(ou + 8 + c.Length());
				}
				return ligne;
			}
			/// « sortie couleur=#abc » -> « couleur » : la premiere cle apres le nom.
			NkString Suite(const char *s) {
				NkString c;
				while (*s && (*s == ' ' || Commence(s, "sortie ")))
					s += *s == ' ' ? 1 : 7;
				for (; *s && *s != '=' && *s != ' '; ++s)
					c.Append(*s);
				return c;
			}
			/// Une commande que la demande appelle : un verbe qui porte sur toute la matiere, une
			/// proposition (meme cible), un noeud que la demande nomme, ou un noeud que l'IA vient d'ajouter.
			bool Demandee(const NkTexDocument &doc, const NkString &ligne, const NkString &demande, const NkVector<NkString> &props, const NkVector<NkString> &avant) {
				const char *s = nullptr;
				const NkString v = PremierMot(ligne.CStr(), &s);
				static const char *const kLibres[] = {"variante", "palette", "annuler", "retablir", "modele", "nouveau", "ajouter", "grouper", "degrouper", "renommer", "placer", "ranger", "titre", "tuile"};
				for (const char *k : kLibres)
					if (Est(v.CStr(), k))
						return true;
				if (Question(v.CStr()) || !s)
					return true;
				NkVector<NkString> vises;
				vises.PushBack(PremierMot(s, &s)); // « regler nom », « couche nom », « relier a.s -> b.e »
				if (Est(v.CStr(), "relier"))
					if (const char *f = Cherche(ligne.CStr(), "->"))
						vises.PushBack(PremierMot(f + 2));
				for (usize i = 0; i < vises.Size(); ++i) {
					NkString n;
					for (const char *p = vises[i].CStr(); *p && *p != '.'; ++p)
						n.Append(*p);
					if (Est(n.CStr(), "sortie"))
						continue; // nommee par toutes les propositions : elle ne dit rien
					bool neuf = doc.Trouve(n.CStr()) != graph::NK_NODE_INVALID;
					for (usize k = 0; k < avant.Size(); ++k)
						neuf = neuf && !(avant[k] == n);
					if (neuf || Nomme(demande, n))
						return true;
				}
				const NkString motif = ValeurDe(ligne.CStr(), "motif=");
				for (usize i = 0; i < props.Size(); ++i) {
					const char *q = nullptr;
					const NkString vp = PremierMot(props[i].CStr(), &q);
					if (!(vp == v) || !q)
						continue;
					if (PremierMot(q) == vises[0]) // « regler sortie » : la meme cle aussi
						return !Est(vises[0].CStr(), "sortie") || Commence(Suite(s).CStr(), Suite(q).CStr());
					if (!motif.Empty() && motif == ValeurDe(props[i].CStr(), "motif="))
						return true;
				}
				return false;
			}
			/// Ce que nos verbes savent faire des mots de la demande, moins ce qui est deja fait.
			void Propositions(const NkTexDocument &doc, const char *demande, NkString &o, const NkVector<NkString> *faites = nullptr, NkVector<NkString> *rendues = nullptr) {
				NkVector<NkString> l;
				NkTexIAConseils(doc, demande, l);
				if (rendues)
					*rendues = l;
				bool titre = false;
				for (usize i = 0; i < l.Size(); ++i) {
					bool deja = false;
					for (usize k = 0; faites && k < faites->Size(); ++k)
						deja = deja || (*faites)[k] == l[i];
					if (deja)
						continue;
					if (!titre)
						Ligne(o, "PROPOSITIONS (garde celles qui servent, ajoute ce qui manque) :");
					titre = true;
					Ligne(o, l[i].CStr());
				}
			}
		} // namespace

		void NkTexIASession::Dire(NkTexIARole role, const NkString &texte) {
			NkTexIAMessage m;
			m.role = role;
			m.texte = texte;
			mMessages.PushBack(m);
		}

		void NkTexIASession::Commencer(const NkTexDocument &doc, const char *demande, NkTexIAMode mode) {
			mEssai = doc; // l'historique compris : l'IA aussi peut « annuler »
			mEssai.hote = NkTexHote();
			mEssai.calcul.Oublier();
			mMessages.Clear();
			mFaites.Clear();
			mTenus.Clear();
			mDefauts = mProse = NkString();
			mDemande = NkString(demande ? demande : "");
			mReponses = 0;
			mEfface = false;
			mMode = mode;
			if (mode == NkTexIAMode::NK_AUTO) {
				mMode = NkTexIAMode::NK_MODIFIER;
				const NkString d = NkTexNormalise(demande);
				static const char *const kCreer[] = {"cree ", "cree_", "creer ", "genere", "invente", "fabrique", "nouvelle texture", "nouvelle matiere", "fais_moi un", "fais moi un", "je veux un ", "je voudrais un "};
				for (const char *k : kCreer)
					if (Cherche(d.CStr(), k))
						mMode = NkTexIAMode::NK_CREER;
				if (Vierge(mEssai))
					mMode = NkTexIAMode::NK_CREER;
			}
			if (mMode == NkTexIAMode::NK_CREER && !Vierge(mEssai)) {
				mEfface = true; // l'ancien document revient par « annuler »
				NkString r;
				mEssai.Executer("nouveau", r);
			}
			mEssai.Calculer(64, mAvant);

			NkString o;
			NkTexIAConsigne(o);
			Dire(NkTexIARole::NK_SYSTEME, o);
			NkTexDocument vide;
			for (auto &e : kExemples) {
				o = NkString(kExGraphe);
				Propositions(vide, e[0], o);
				Ligne(o, "DEMANDE : ", e[0]);
				Dire(NkTexIARole::NK_UTILISATEUR, o);
				Dire(NkTexIARole::NK_ASSISTANT, NkString(e[1]));
			}
			for (auto &e : kExCreer) {
				o = NkString();
				Ligne(o, e[0]);
				Propositions(vide, e[1], o);
				Ligne(o, "DEMANDE : ", e[1]);
				Dire(NkTexIARole::NK_UTILISATEUR, o);
				Dire(NkTexIARole::NK_ASSISTANT, NkString(e[2]));
			}

			o = NkString();
			if (mMode == NkTexIAMode::NK_CREER) {
				if (const NkTexModele *m = NkTexModeleProche(demande)) {
					// Ses noeuds ne sont PAS montres : le petit modele les recopiait au lieu d'adapter.
					Ligne(o, "Le graphe est vide. Commence par « modele ", m->cle, " », puis adapte-le avec palette, variante et couche.");
				} else
					Ligne(o, "Le graphe est vide. Aucun modèle proche : donne le fond avec « regler sortie couleur=... », puis pose les couches.");
			} else {
				NkString t, e;
				NkTexIAConseils(mEssai, demande, mPropositions);
				NkTexIADecrire(mEssai, t, demande, prudent && mPropositions.Size());
				Ligne(o, "LA MATIÈRE :");
				o.Append(t);
				mEssai.Executer("erreurs", e);
				if (!Est(e.CStr(), "aucune erreur"))
					Ligne(o, "DÉFAUTS VUS :\n", e.CStr());
			}
			Propositions(mEssai, demande, o, nullptr, &mPropositions);
			Ligne(o, "DEMANDE : ", mDemande.CStr());
			Dire(NkTexIARole::NK_UTILISATEUR, o);
		}

		void NkTexIASession::Verifier(const NkVector<NkString> &noms, NkString &out) {
			// Un noeud neuf que la sortie ne lit pas : le geste a ete fait, et il ne se voit pas.
			const graph::NkNodeGraph &g = mEssai.Graphe();
			NkVector<graph::NkNodeId> lus;
			lus.PushBack(mEssai.Trouve("sortie"));
			for (usize i = 0; i < lus.Size(); ++i) {
				const graph::NkNode *n = g.Find(lus[i]);
				for (usize k = 0; n && k < n->sockets.Size(); ++k)
					if (const graph::NkLink *l = g.IncomingOf(n->id, (int32)k)) {
						bool deja = false;
						for (usize j = 0; j < lus.Size(); ++j)
							deja = deja || lus[j] == l->fromNode;
						if (!deja)
							lus.PushBack(l->fromNode);
					}
			}
			for (usize i = 0; i < noms.Size(); ++i) {
				const graph::NkNodeId n = mEssai.Trouve(noms[i].CStr());
				bool lu = n == graph::NK_NODE_INVALID;
				for (usize j = 0; j < lus.Size(); ++j)
					lu = lu || lus[j] == n;
				if (!lu)
					Ligne(out, "« ", noms[i].CStr(), " » n'est relié à rien, il ne se voit pas : « relier ", noms[i].CStr(), " -> autre.entree », ou « retirer ».");
			}
			bool visible = false;
			for (usize i = 0; i < mFaites.Size(); ++i)
				visible = visible || !SansImage(PremierMot(mFaites[i].CStr()).CStr());
			NkTexCartes c;
			NkString e;
			if (!mEssai.Calculer(64, c, &e)) {
				Ligne(out, "l'image ne se calcule pas : ", e.CStr());
				return;
			}
			if (visible && Ecart(c.couleur, mAvant.couleur) < 0.002f && Ecart(c.orm, mAvant.orm) < 0.002f && Ecart(c.normale, mAvant.normale) < 0.002f)
				Ligne(out, "l'image n'a pas changé : la demande n'est pas faite.");
			const graph::NkNodeId so = mEssai.Trouve("sortie");
			const graph::NkGraphValue *v = g.SocketDefault(so, "couleur", graph::NkSocketDir::Input);
			if (!g.IncomingOf(so, g.Find(so)->FindSocket("couleur", graph::NkSocketDir::Input)) && !(v && v->IsSet()))
				Ligne(out, "sortie.couleur n'est reliée à rien : la matière est grise.");
		}

		NkTexIAEtat NkTexIASession::Recevoir(const char *reponse) {
			++mReponses;
			Dire(NkTexIARole::NK_ASSISTANT, NkString(reponse ? reponse : ""));
			NkVector<NkString> l;
			NkTexIALire(mEssai, reponse, l, mProse);
			NkString defauts, infos;
			const bool rien = mReponses > 1 && mFaites.Size() && Commence(NkTexNormalise(PremierMot(reponse ? reponse : "").CStr()).CStr(), "rien");
			if (!l.Size() && !rien)
				Ligne(defauts, "aucune commande lue. Réponds par des lignes comme : variante lumiere=1.2");

			// les noms presents avant : le reste est a l'IA
			auto Noms = [&](NkVector<NkString> &o) {
				for (uint32 i = 0; i < mEssai.Graphe().RawNodeCount(); ++i)
					if (const graph::NkNode *n = mEssai.Graphe().RawNodeAt(i))
						if (n->alive)
							o.PushBack(n->label);
			};
			NkVector<NkString> avant, apres, neufs;
			Noms(avant);
			const NkString dite = NkTexNormalise(mDemande.CStr());
			const bool filtre = prudent && mMode == NkTexIAMode::NK_MODIFIER && mPropositions.Size() != 0;
			const usize faitesAvant = mFaites.Size();
			NkString ecartees;
			for (usize i = 0; i < l.Size(); ++i) {
				NkString v = PremierMot(l[i].CStr());
				NkString r;
				const bool efface = Est(v.CStr(), "modele") || Est(v.CStr(), "nouveau");
				const bool fichier = Est(v.CStr(), "exporter") || Est(v.CStr(), "apercu");
				if (efface && mMode == NkTexIAMode::NK_MODIFIER) {
					Ligne(defauts, "« ", l[i].CStr(), " » : le graphe n'est pas vide, ce serait tout effacer. Modifie-le : variante, palette, couche, regler, retirer.");
					continue;
				}
				if (fichier && !autoriseFichiers) {
					Ligne(defauts, "« ", l[i].CStr(), " » : écrire un fichier est un geste de l'utilisateur.");
					continue;
				}
				if (fichier || Est(v.CStr(), "appliquer")) { // joue a la fin, sur le vrai document
					mFaites.PushBack(l[i]);
					continue;
				}
				if (Est(v.CStr(), "couche") || (Est(v.CStr(), "ajouter") && Cherche(l[i].CStr(), " type="))) { // « ajouter lames type=briques colonnes=10 »
					const NkString mieux = CoucheEnReglage(mEssai, l[i].CStr());
					if (!mieux.Empty()) {
						l[i] = mieux;
						v = NkString("regler");
					}
				}
				if (prudent && Est(v.CStr(), "couche"))
					l[i] = CouleurProposee(l[i], mPropositions);
				// Une palette que personne n'a demandee (« un bois sombre » rendu bleu canard) : la
				// matiere garde ses couleurs, « variante » les assombrit.
				bool palette = false;
				for (usize k = 0; k < mPropositions.Size(); ++k)
					palette = palette || Commence(mPropositions[k].CStr(), "palette ");
				const bool teinte = prudent && mPropositions.Size() && !palette && Est(v.CStr(), "palette");
				bool soi = false; // « couche bois » sur un bois : la matiere ne se recouvre pas elle-meme
				if (filtre && Est(v.CStr(), "couche")) {
					const char *s = nullptr;
					PremierMot(l[i].CStr(), &s);
					const NkString nom = PremierMot(s ? s : "");
					const NkTexModele *a = NkTexModeleProche(nom.CStr()), *b = NkTexModeleProche(mEssai.Titre().CStr());
					soi = a && a == b;
					for (usize k = 0; k < mPropositions.Size(); ++k)
						soi = soi && !Commence(mPropositions[k].CStr(), (NkString("couche ") + nom).CStr());
				}
				if (teinte || soi || (filtre && !Demandee(mEssai, l[i], dite, mPropositions, avant))) {
					Ligne(ecartees, l[i].CStr());
					continue;
				}
				const char *vise = nullptr;
				PremierMot(l[i].CStr(), &vise);
				if (mMode == NkTexIAMode::NK_CREER && Est(v.CStr(), "couche") && vise) {
					// « modele lin » puis « couche tissu motif=tissage » : la matiere est deja la, une couche la cacherait
					const NkString nom = PremierMot(vise);
					const NkTexModele *m = NkTexModeleProche(nom.CStr());
					bool posee = false;
					for (usize k = 0; m && k < mFaites.Size(); ++k)
						posee = posee || mFaites[k] == NkString("modele ") + NkString(m->cle);
					if (posee) {
						Ligne(mProse, "écartée, la matière est déjà posée : ", l[i].CStr());
						continue;
					}
				}
				bool deja = false; // un petit modele redit ce qui est deja fait : on ne le fait pas deux fois
				for (usize k = 0; mReponses > 1 && k < mFaites.Size(); ++k)
					deja = deja || mFaites[k] == l[i];
				const bool defait = mReponses > 1 && (Est(v.CStr(), "annuler") || Est(v.CStr(), "retirer"));
				if (mReponses > 1 && Est(v.CStr(), "delier") && vise) // ni un fil qu'elle vient de poser
					for (usize k = 0; k < mFaites.Size(); ++k)
						if (const char *f = Commence(mFaites[k].CStr(), "relier ") ? Cherche(mFaites[k].CStr(), "->") : nullptr)
							deja = deja || PremierMot(f + 2) == PremierMot(vise);
				for (usize k = 0; defait && k < mTenus.Size(); ++k) // ni defaire ce qui vient d'etre fait, et qui se voit
					deja = deja || Est(v.CStr(), "annuler") || mTenus[k] == NkTexNormalise(vise);
				if (deja)
					continue;
				const uint32 version = mEssai.Version();
				if (!mEssai.Executer(l[i].CStr(), r)) {
					Ligne(defauts, "« ", l[i].CStr(), " » : ", r.CStr());
					continue;
				}
				if (Question(v.CStr()))
					Ligne(infos, l[i].CStr(), " :\n", r.CStr());
				else if (Est(v.CStr(), "annuler") && mFaites.Size())
					mFaites.PopBack(); // elle revient sur sa propre ligne
				else if (mEssai.Version() != version)
					mFaites.PushBack(l[i]);
			}
			if (!ecartees.Empty()) {
				Ligne(mProse, "écartées, la demande n'en parle pas :\n", ecartees.CStr());
				if (mFaites.Size() == faitesAvant && !mFaites.Size())
					Ligne(defauts, "la demande ne parle pas de ces nœuds :\n", ecartees.CStr(), "Recopie celles des PROPOSITIONS qui servent.");
			}
			Noms(apres);
			for (usize i = 0; i < apres.Size(); ++i) {
				bool vu = false;
				for (usize j = 0; j < avant.Size(); ++j)
					vu = vu || avant[j] == apres[i];
				if (!vu)
					neufs.PushBack(apres[i]);
			}
			const usize avantVerif = defauts.Length();
			Verifier(neufs, defauts);
			for (usize i = 0; i < neufs.Size(); ++i) {
				NkString cite("« ");
				cite.Append(neufs[i]);
				cite.Append(" » n'est relié");
				if (!Cherche(defauts.CStr() + avantVerif, cite.CStr()))
					mTenus.PushBack(neufs[i]);
			}
			mDefauts = defauts;
			if ((defauts.Empty() && infos.Empty()) || mReponses >= reponsesMax || sSansRetour)
				return mFaites.Size() ? NkTexIAEtat::NK_FINI : NkTexIAEtat::NK_ECHEC;

			NkString o, t;
			if (mFaites.Size()) {
				Ligne(o, "DÉJÀ FAIT, ne le redis pas :");
				for (usize i = 0; i < mFaites.Size(); ++i)
					Ligne(o, mFaites[i].CStr());
			}
			if (!defauts.Empty())
				Ligne(o, "REFUSÉ :\n", defauts.CStr());
			if (!infos.Empty())
				Ligne(o, "RÉPONSES :\n", infos.CStr());
			NkTexIADecrire(mEssai, t, mDemande.CStr(), filtre);
			Ligne(o, "LA MATIÈRE MAINTENANT :\n", t.CStr());
			Propositions(mEssai, mDemande.CStr(), o, &mFaites, &mPropositions);
			Ligne(o, "DEMANDE : ", mDemande.CStr());
			Ligne(o, "Écris seulement les commandes qui manquent encore. Si la demande est déjà faite, réponds : rien");
			Dire(NkTexIARole::NK_UTILISATEUR, o);
			return NkTexIAEtat::NK_ENCORE;
		}

		bool NkTexIASession::Poser(NkTexDocument &doc, NkString &rendu) const {
			rendu = NkString();
			if (!mFaites.Size()) {
				Ligne(rendu, "rien n'a ete pose. ", mDefauts.CStr());
				return false;
			}
			usize i = 0;
			uint32 refus = 0;
			auto Jouer = [&](const char *l) {
				NkString r;
				const bool ok = doc.Executer(l, r);
				refus += ok ? 0u : 1u;
				Ligne(rendu, ok ? "" : "REFUSE ", l, " : ", r.CStr());
			};
			// « annuler » porte sur l'historique de l'utilisateur : hors du lot
			for (; i < mFaites.Size(); ++i) {
				const NkString v = PremierMot(mFaites[i].CStr());
				if (!Est(v.CStr(), "annuler") && !Est(v.CStr(), "retablir"))
					break;
				Jouer(mFaites[i].CStr());
			}
			if (i < mFaites.Size()) {
				doc.OuvrirLot();
				if (mEfface)
					Jouer("nouveau");
				const uint32 avant = doc.Graphe().NodeCount();
				for (; i < mFaites.Size(); ++i)
					Jouer(mFaites[i].CStr());
				if (doc.Graphe().NodeCount() != avant) {
					NkString r;
					doc.Executer("ranger neufs", r);
				}
				doc.FermerLot();
			}
			if (!mDefauts.Empty())
				Ligne(rendu, "reste : ", mDefauts.CStr());
			return refus < (uint32)mFaites.Size();
		}

	} // namespace textures
} // namespace nkentseu
