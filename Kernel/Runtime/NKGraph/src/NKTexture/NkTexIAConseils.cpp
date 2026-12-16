// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    NKTexture/NkTexIAConseils.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// LES PROPOSITIONS : des mots de la demande vers des commandes toutes faites. Un petit modele
// (3 milliards de parametres) COPIE bien une commande et en INVENTE mal une : « mate » lui donne
// « rugosite=-0.6 », « bleu nuit » un bleu de ciel. On lui montre donc ce que nos verbes savent
// faire de chaque mot ; il choisit, complete et ordonne. Un grand modele peut les ignorer.
//
// Le lexique est general (des adjectifs et des matieres courantes), jamais une phrase entiere.

#include "NKMath/NkFunctions.h"
#include "NKTexture/NkTexIA.h"

namespace nkentseu {
	namespace textures {

		namespace {
			bool Commence(const char *s, const char *d) {
				for (; *d; ++s, ++d)
					if (*s != *d)
						return false;
				return true;
			}
			bool Est(const NkString &a, const char *b) {
				return a == NkString(b);
			}
			/// `m` repond-il a l'un des radicaux de « a|b!|c » ? « b! » : le mot entier.
			bool Repond(const NkString &m, const char *radicaux) {
				NkString r;
				for (const char *p = radicaux;; ++p) {
					if (*p && *p != '|') {
						r.Append(*p);
						continue;
					}
					const usize n = r.Length();
					if (n && (r[n - 1] == '!' ? m == NkString(r.CStr(), n - 1) : Commence(m.CStr(), r.CStr())))
						return true;
					r = NkString();
					if (!*p)
						return false;
				}
			}

			struct Entree {
					const char *mots;	 ///< radicaux ; « ! » : mot entier
					const char *commande;
					const char *inverse; ///< « trop brillant », « moins brillant »
					const char *fort;	 ///< « completement mat »
					bool matiere;		 ///< l'adjectif doit porter sur la matiere (« des joints clairs » : non)
			};
			const Entree kLexique[] = {
				{"sombre|fonc|assombri|obscur", "variante lumiere=0.5", "variante lumiere=1.6", "variante lumiere=0.3", true},
				{"clair|eclairci|pale!|pales!", "variante lumiere=1.5", "variante lumiere=0.6", "variante lumiere=2", true},
				{"huil|verni|brill|mouill|cire!|ciree!|lustr|poli!|polie!|polis!|polies!|satin|laqu|patin|luisant", "variante brillant=0.3", "variante mat=0.3", "variante brillant=0.6", false},
				{"mat!|mate!|mats!|mates!|sec!|seche!", "variante mat=0.3", "variante brillant=0.3", "variante mat=1", false},
				{"vif!|vive!|vifs!|vives!|eclatant|intense", "variante saturation=1.5", "variante saturation=0.6", "variante saturation=2", false},
				{"tern|delav|fane", "variante saturation=0.5", "variante saturation=1.4", "variante saturation=0.3", false},
				{"chaud|chaleur|chaleureu|cosy!|cozy!", "variante chaleur=0.45", "variante chaleur=-0.35", "variante chaleur=0.8", false},
				{"froid|glacial", "variante chaleur=-0.45", "variante chaleur=0.35", "variante chaleur=-0.8", false},
				{"rugueu|rapeu|granuleu|epais|dense!", "variante relief=1.8", "variante relief=0.5", "variante relief=3", false},
				{"lisse", "variante relief=0.4", "variante relief=2", "variante relief=0.15", false},
				{"grossi|gros!|grosse!|grosses!|large", "variante taille=2", "variante taille=0.5", "variante taille=3", false},
				{"fin!|fine!|fins!|fines!|petit", "variante taille=0.5", "variante taille=2", "variante taille=0.33", false},
				{"relief|profond", "variante relief=2", "variante relief=0.5", "variante relief=3", false},
				{"use!|usee!|uses!|usees!|usure|abim|erafl", "couche usure motif=aretes couleur=#9a8c78 quantite=0.15 rugosite=0.8", "", "", false},
				{"vieux!|vieil!|vieille!|vieilles!|ancien|antique", "couche patine motif=taches couleur=#6b6254 quantite=0.2 rugosite=0.9 opacite=0.5", "", "", false},
				{"fissur|fendu|fendill|craquel|lezard", "couche fissures motif=craquelures couleur=#2a241d quantite=0.05 rugosite=0.95 relief=-0.5", "", "", false},
				{"veine!|veines!|veinure", "couche veines motif=veines couleur=#8d8f92 quantite=0.08", "", "", false},
				{"sale!|sales!|sali!|salie!|salis!|salies!|salete|crass|crade|encrass|poussier|tache!|taches!|tachee", "couche salete motif=taches couleur=#6f6650 quantite=0.35 rugosite=0.95 opacite=0.5", "", "", false},
				{"rouill", "couche rouille motif=taches couleur=#8a4520 quantite=0.25 rugosite=0.9", "", "", false},
				{"mousse", "couche mousse motif=creux couleur=#4f6630 quantite=0.35 rugosite=0.95 relief=0.2", "", "", false},
				{"lichen", "couche lichen motif=taches couleur=#a9a35c quantite=0.2 rugosite=0.95", "", "", false},
				{"neige|givre", "couche neige motif=creux couleur=#eef3f7 quantite=0.35 rugosite=0.8", "", "", false},
				{"raye!|rayee!|rayes!|rayees!|rayure|griff", "couche rayures motif=rayures couleur=#d8d8d4 quantite=0.1 rugosite=0.6", "", "", false},
				{"coulure|couler|ruissel|humid|suint", "couche coulures motif=coulures couleur=#2a2823 quantite=0.25 rugosite=0.5", "", "", false},
				{"brique", "couche briques motif=briques couleur=#9a4630 quantite=0.85 echelle=4 rugosite=0.9 relief=0.5", "", "", false},
				// « trop propre » demande le contraire ; « propre » tout seul retire les saletes posees (plus bas)
				{"propre|impeccab|immacul", "", "couche salete motif=taches couleur=#6f6650 quantite=0.35 rugosite=0.95 opacite=0.5", "", false},
				{"neuf!|neuve!|neufs!|neuves!", "", "couche usure motif=aretes couleur=#9a8c78 quantite=0.15 rugosite=0.8", "", false},
				{"unifor|monoton|regulier", "", "couche patine motif=taches couleur=#6b6254 quantite=0.2 rugosite=0.9 opacite=0.5", "", false},
				{"fade!|fades!|morne|triste", "variante saturation=1.5", "variante saturation=1.5", "variante saturation=2", false}, // « trop fade » : en veut plus
				{"plat!|plate!|plats!|plates!", "variante relief=0.4", "variante relief=2", "variante relief=0.15", false},
				{"annul|defais|defaire", "annuler", "", "", false},
			};
			const char *const kElements = "lame|carreau|pierre|fil!|fils!|brique|planche|cellule|perle|feuille|brin|maille|element|motif|galet|tuile|rang!|rangs!|caillou";
			/// Des noms qui sont d'abord une matiere : une couleur seulement apres un nom de couleur.
			const char *const kMatieres = "mousse!|rouille!|rust!|terre!|sable!|sand!|brique!|cuivre!|bronze!|or!|gold!|argent!|silver!|creme!|chocolat!";

			/// Le nom de couleur que porte `m` au feminin ou au pluriel ; rend faux si ce n'en est pas un.
			bool Couleur(const NkString &m, NkString &nom, float32 c[3]) {
				NkString e = m;
				static const char *const kDerivees[][2] = {{"rougeat", "rouge"}, {"rougeo", "rouge"}, {"bleut", "bleu_clair"}, {"verdat", "vert"}, {"jaunat", "jaune"}, {"jauni", "ivoire"}, {"noirat", "noir"},
														   {"noirci", "noir"}, {"blanchat", "blanc"}, {"blanchi", "blanc"}, {"grisat", "gris"}, {"brunat", "brun"}, {"orange", "orange"}, {"rosat", "rose"}, {"dore", "or"}, {"argente", "argent"}};
				for (auto &d : kDerivees) // « rougeoyant », « bleute », « doree »
					if (Commence(m.CStr(), d[0])) {
						nom = NkString(d[1]);
						return NkTexLireCouleur(d[1], c);
					}
				for (int32 tour = 0; tour < 4 && e.Length() > 2; ++tour) {
					if (tour == 1) {
						const char f = e[e.Length() - 1];
						if (f == 's' || f == 'x')
							e = NkString(e.CStr(), e.Length() - 1);
					} else if (tour == 2) {
						if (Est(e, "blanche"))
							e = NkString("blanc");
						else if (Est(e, "violette"))
							e = NkString("violet");
						else if (e[e.Length() - 1] == 'e')
							e = NkString(e.CStr(), e.Length() - 1);
					} else if (tour == 3 && Est(e, "gri")) // « grise » et « gris » : le s est du mot
						e = NkString("gris");
					if (NkTexLireCouleur(e.CStr(), c)) {
						nom = e;
						return true;
					}
				}
				return false;
			}
			/// Ce qu'on fait, jamais ce qu'on voit : « je les veux vert », « rends le bleu » n'est pas une couche « veux ».
			const char *const kVerbes = "veux|veut|voud|aimer|souhait|prefer|fais!|fait!|faire!|rend|mets!|met!|mett|pass|pein|repein|teins!|teind|color|chang|soit!|sois!|soient!|tourn|devien";
			/// Enlever. « ni » prolonge : « sans usure ni tache ».
			const char *const kOter = "enlev|retir|supprim|efface|ote!|otes!|oter!|sans!|ni!|gomme|vire!|vires!|virer!|virez!|degag|elimin|nettoi|nettoy|debarrass|arrach";
			const char *const kPoser = "ajout|rajout|mets!|met!|mett|pose!|poser!|fais!|rend!|rends!";
			/// Le melange qui pose les carreaux (pierres, briques) sur leur joint : son `fond` EST le joint.
			NkString JointDe(const NkTexDocument &d) {
				const graph::NkNodeGraph &g = d.Graphe();
				for (uint32 i = 0; i < g.RawNodeCount(); ++i) {
					const graph::NkNode *n = g.RawNodeAt(i);
					if (!n || !n->alive || !Est(n->type, "melange") || g.IncomingOf(n->id, n->FindSocket("fond", graph::NkSocketDir::Input)))
						continue;
					const graph::NkGraphValue *v = g.SocketDefault(n->id, "fond", graph::NkSocketDir::Input);
					const graph::NkLink *l = g.IncomingOf(n->id, n->FindSocket("masque", graph::NkSocketDir::Input));
					if (!v || v->numbers.Size() < 3)
						continue;
					for (int32 pas = 0; l && pas < 4; ++pas) { // directement, ou a travers un seuil
						const graph::NkNode *q = g.Find(l->fromNode);
						if (Est(q->type, "briques") || Est(q->type, "cellules"))
							return n->label;
						l = g.IncomingOf(q->id, 0);
					}
				}
				return NkString();
			}
			/// Le premier noeud dont le nom commence par `mot` (sans son pluriel), ou vide.
			bool ANoeud(const NkTexDocument &d, const NkString &mot) {
				NkString m = mot;
				if (m.Length() > 3 && (m[m.Length() - 1] == 's' || m[m.Length() - 1] == 'x'))
					m = NkString(m.CStr(), m.Length() - 1);
				for (uint32 i = 0; i < d.Graphe().RawNodeCount() && m.Length() > 2; ++i)
					if (const graph::NkNode *n = d.Graphe().RawNodeAt(i))
						if (n->alive && Commence(NkTexNormalise(n->label.CStr()).CStr(), m.CStr()))
							return true;
				return false;
			}
		} // namespace

		void NkTexIAConseils(const NkTexDocument &doc, const char *demande, NkVector<NkString> &out, bool creer, bool *approche) {
			out.Clear();
			const graph::NkNodeGraph &g = doc.Graphe();
			const NkString p = NkTexIALirePhrase(demande);
			const NkTexModele *base = creer ? NkTexModeleProche(p.CStr()) : NkTexModeleProche(doc.Titre().CStr());
			if (approche)
				*approche = false;
			NkVector<NkString> w;
			NkVector<bool> coupe; // une virgule ou un point avant ce mot
			{
				NkString mot;
				bool c = true;
				for (const char *s = p.CStr();; ++s) {
					if ((*s >= 'a' && *s <= 'z') || (*s >= '0' && *s <= '9')) {
						mot.Append(*s);
						continue;
					}
					if (mot.Length()) {
						w.PushBack(mot);
						coupe.PushBack(c);
						c = false;
					}
					mot = NkString();
					c = c || *s == ',' || *s == '.' || *s == ':' || *s == ';';
					if (!*s)
						break;
				}
			}
			const usize N = w.Size();
			/// Une ligne par cle : « mat=0.3 » puis « mat=1 », la seconde prend la place.
			auto Proposer = [&](const NkString &l) {
				const char *e = l.CStr();
				usize n = 0;
				while (e[n] && e[n] != '=' && !(Commence(e, "couche ") && n > 7 && e[n] == ' '))
					++n;
				for (usize i = 0; i < out.Size(); ++i)
					if (Commence(out[i].CStr(), NkString(e, n).CStr())) {
						out[i] = l;
						return;
					}
				out.PushBack(l);
			};
			/// Le mot nomme-t-il la matiere elle-meme ? (un mot cle de la bibliotheque, ou « matiere »)
			auto Matiere = [&](const NkString &m) {
				return Repond(m, "matiere|texture|surface|tout!|toute!|le!|la!|les!|ce!|cette!") || NkTexModeleProche(m.CStr()) != nullptr;
			};

			// ── Revenir en arriere, et rien d'autre ─────────────────────────────────
			for (usize i = 0; i < N && !creer; ++i)
				if (Repond(w[i], "annul|defais|defaire|undo") || (Est(w[i], "avant") && i && Repond(w[i - 1], "comme|etait|etat|d!")) || (Repond(w[i], "revien|revenir|retour|reviens") && i + 1 < N && Repond(w[i + 1], "a!|en!|au!|arriere")) ||
					(Repond(w[i], kOter) && i + 3 < N && Est(w[i + 1], "ce") && Est(w[i + 2], "que") && Repond(w[i + 3], "tu!|j!|on!|l!"))) { // « enleve ce que tu viens de faire »
					out.PushBack(NkString("annuler"));
					return;
				}

			// ── Une matiere cassee : les fils que « erreurs » propose ───────────────
			for (usize i = 0; i < N; ++i)
				if (Repond(w[i], "corrig|repar|gris!|grise!|defaut|problem|remet|perdu|disparu|casse|bizarre") ||
					(Est(w[i], "plus") && i && (Est(w[i - 1], "a") || Est(w[i - 1], "y")))) {
					NkString r;
					NkTexDocument d = doc;
					d.hote = NkTexHote();
					d.Executer("erreurs", r);
					for (const char *s = r.CStr(); *s; ++s)
						if (Commence(s, "\xC2\xAB relier ")) { // « relier a -> b »
							NkString l;
							for (s += 3; *s && !Commence(s, " \xC2\xBB"); ++s)
								l.Append(*s);
							Proposer(l);
							if (!*s)
								break;
						}
					break;
				}
			if (out.Size())
				return; // reparer, et rien d'autre : « toute grise » n'est pas une couleur voulue

			// ── Enlever : une couche, un reglage du meme nom, un noeud ──────────────
			NkVector<bool> pris;
			pris.Resize(N, false);
			for (usize i = 0; i < N; ++i) {
				if (!Repond(w[i], kOter))
					continue;
				for (usize j = i + 1; j < N && j < i + 5 && !coupe[j] && !Repond(w[j], kPoser); ++j) {
					NkString m = w[j];
					if (m.Length() > 3 && m[m.Length() - 1] == 's')
						m = NkString(m.CStr(), m.Length() - 1);
					if (m.Length() < 3 || Repond(m, "les!|des!|une!"))
						continue;
					NkString l;
					for (int32 tour = 0; tour < 3 && l.Empty(); ++tour)
						for (uint32 k = 0; k < g.RawNodeCount() && l.Empty(); ++k) {
							const graph::NkNode *n = g.RawNodeAt(k);
							const NkTexNature *nat = n && n->alive ? NkTexTrouveNature(n->type.CStr()) : nullptr;
							if (!nat || NkString(nat->cle) == NkString("sortie"))
								continue;
							if (tour == 0) {
								const graph::NkGraphValue *v = g.FindProp(n->id, NK_TP_GROUPE);
								const NkString gr = v ? NkTexNormalise(v->text.CStr()) : NkString();
								if (!gr.Empty() && Commence(gr.CStr(), m.CStr()))
									l = NkString("retirer ") + gr;
							} else if (tour == 1) {
								for (uint32 q = 0; q < nat->nReglages; ++q)
									if (m == NkString(nat->reglages[q].nom))
										l = NkString("regler ") + n->label + NkString(" ") + m + NkString("=0");
							} else if (Commence(NkTexNormalise(n->label.CStr()).CStr(), m.CStr()))
								l = NkString("retirer ") + n->label;
						}
					if (!l.Empty()) {
						Proposer(l);
						pris[j] = true;
						continue;
					}
					// rien de ce nom : surtout ne pas l'AJOUTER. « sans brillance » : le contraire ; « sans tache » : rien
					for (const Entree &e : kLexique)
						if (!pris[j] && e.commande[0] && Repond(w[j], e.mots)) {
							pris[j] = true;
							if (e.inverse[0] && !Repond(w[i], "nettoi|nettoy"))
								Proposer(NkString(e.inverse));
						}
				}
			}
			// ── « blanc comme neige », « lisse comme du verre » : une comparaison, pas une couche de neige ─
			for (usize i = 1; i + 1 < N; ++i) {
				float32 c[3];
				NkString nom;
				bool dit = Est(w[i], "comme") && Couleur(w[i - 1], nom, c);
				for (const Entree &e : kLexique)
					dit = dit || (Est(w[i], "comme") && Repond(w[i - 1], e.mots));
				for (usize j = i + 1; dit && j < N && j < i + 4 && !coupe[j]; ++j) {
					pris[j] = true;
					if (!Repond(w[j], "le!|la!|l!|un!|une!|du!|de!|des!|d!"))
						break;
				}
			}
			// ── « des dalles de marbre » : la matiere, et les joints du dallage ────
			for (usize i = 0; i + 2 < N && creer; ++i) {
				const NkTexModele *m = Repond(w[i], "dalle|dallage|carreau|carrelage|pave") && Repond(w[i + 1], "de!|en!|d!") ? NkTexModeleProche(w[i + 2].CStr()) : nullptr;
				if (m && m == base && !Repond(w[i], m->cle) && !Repond(NkString(m->cle), "carrelage|briques|tuiles|perles|indigo|vannerie|pierre|gravier"))
					Proposer(NkString("couche joints motif=quadrillage couleur=#8f8a82 echelle=3 rugosite=0.9 relief=-0.2"));
			}
			// ── « propre », « comme neuf » : les saletes posees s'en vont ───────────
			for (usize i = 0; i < N && !creer; ++i) {
				if (!Repond(w[i], "propre|impeccab|immacul|neuf!|neuve!|nettoi|nettoy") || (i && Repond(w[i - 1], "trop!|pas!|moins!")))
					continue;
				for (uint32 k = 0; k < g.RawNodeCount(); ++k) {
					const graph::NkNode *n = g.RawNodeAt(k);
					const graph::NkGraphValue *v = n && n->alive ? g.FindProp(n->id, NK_TP_GROUPE) : nullptr;
					const NkString gr = v ? NkTexNormalise(v->text.CStr()) : NkString();
					if (!gr.Empty() && Repond(gr, "sale|salis|usure|patine|rouille|tache|poussiere|rayure|coulure|lichen|fissure|crasse|boue"))
						Proposer(NkString("retirer ") + gr);
				}
			}

			// ── Les couleurs nommees ────────────────────────────────────────────────
			NkVector<NkTexArret> teintes; // celles qui vont a toute la matiere : « rouge et noir »
			for (usize i = 0; i < N; ++i) {
				float32 c[3], q[3];
				NkString nom, suite;
				if (pris[i] || !Couleur(w[i], nom, c) || Repond(nom, kMatieres))
					continue;
				usize fin = i;
				if (i + 1 < N && !coupe[i + 1]) {
					NkString deux = nom + NkString("_") + w[i + 1];
					if (NkTexLireCouleur(deux.CStr(), q) || Couleur(w[i + 1], suite, q)) { // bleu nuit ; rouge bordeaux
						for (int32 k = 0; k < 3; ++k)
							c[k] = q[k];
						fin = i + 1;
					} else if (Repond(w[i + 1], "fonc|sombre|clair|pale")) {
						NkTexTeinter(c, 0.f, 1.f, Repond(w[i + 1], "fonc|sombre") ? 0.35f : 2.f, q);
						for (int32 k = 0; k < 3; ++k)
							c[k] = q[k] > 1.f ? 1.f : q[k];
						fin = i + 1;
					}
				}
				for (usize k = i; k <= fin; ++k)
					pris[k] = true;
				// A quoi va-t-elle ? « des joints gris » : aux joints ; « du lin gris », « en gris » : a tout.
				usize a = i;
				while (a > 0 && !coupe[a] && Repond(w[a - 1], "bien!|tres!|plus!|peu!|un!|tout!|toute!|assez!|bien!|vieux!|vieille!|couleur!|de!"))
					--a;
				const NkString joint = a > 0 && Repond(w[a - 1], "joint") ? JointDe(doc) : NkString();
				// un nom qu'on ne connait pas, dans une creation : c'est la matiere elle-meme (« une nappe rouge »)
				const bool inconnu = creer && a > 0 && !Repond(w[a - 1], "joint") && !NkTexCoucheMotif(w[a - 1].CStr()) && !(a > 1 && Repond(w[a - 2], "avec|et!"))
									 && !(a > 2 && Repond(w[a - 3], "avec|et!"));
				bool lexique = false;
				for (const Entree &e : kLexique)
					lexique = lexique || (a > 0 && Commence(e.commande, "couche ") && Repond(w[a - 1], e.mots));
				const bool tout = a == 0 || coupe[a] || Repond(w[a - 1], kVerbes) || Est(w[a - 1], "en") || Est(w[a - 1], "et") || Matiere(w[a - 1]) || (a > 0 && joint.Empty() && ANoeud(doc, w[a - 1])) || (inconnu && !lexique);
				if (approche && fin + 1 < N && !coupe[fin + 1] && !NkTexIAMotVide(w[fin + 1].CStr()) && !Matiere(w[fin + 1]) && !Couleur(w[fin + 1], suite, q))
					*approche = true; // « vert amande » : on ne connait que « vert », un modele saura peut-etre mieux
				NkString l;
				if (tout) {
					NkTexArret t;
					for (int32 k = 0; k < 3; ++k)
						t.c[k] = c[k];
					teintes.PushBack(t);
				} else if (!joint.Empty()) {
					Proposer(NkString("regler ") + joint + NkString(" fond=") + NkTexEcrireCouleur(c));
				} else {
					// la couleur va a la couche que le meme mot propose (« briques rouges ») ou s'annonce seule
					const char *motif = NkTexCoucheMotif(w[a - 1].CStr());
					const bool fin2 = motif && (Commence(motif, "veines") || Commence(motif, "craquelures"));
					l = NkString("couche ") + w[a - 1] + NkString(" motif=") + NkString(motif ? motif : "taches") + NkString(" couleur=") + NkTexEcrireCouleur(c) + NkString(fin2 ? " quantite=0.08" : " quantite=0.25");
					for (const Entree &e : kLexique)
						if (Commence(e.commande, "couche ") && Repond(w[a - 1], e.mots)) {
							const char *s = e.commande;
							l = NkString();
							while (*s && !Commence(s, "couleur="))
								l.Append(*s++);
							l.Append("couleur=");
							l.Append(NkTexEcrireCouleur(c));
							while (*s && *s != ' ')
								++s;
							l.Append(s);
							pris[a - 1] = true;
						}
					if (Repond(w[a - 1], "joint")) // le joint est DESSOUS : la couleur du fond
						l = NkString("regler sortie couleur=") + NkTexEcrireCouleur(c);
					Proposer(l);
				}
			}

			if (teintes.Size() == 1) { // une couleur : elle-meme, son ombre et sa lumiere
				const float32 *c = teintes[0].c;
				float32 s[3], h[3];
				NkTexTeinter(c, 0.f, 1.f, 0.55f, s);
				NkTexTeinter(c, 0.f, 1.f, 1.5f, h);
				for (float32 &x : h)
					x = x > 1.f ? 1.f : x;
				Proposer(NkString("palette ") + NkTexEcrireCouleur(s) + NkString(" ") + NkTexEcrireCouleur(c) + NkString(" ") + NkTexEcrireCouleur(h));
			} else if (teintes.Size() >= 2) { // deux couleurs : l'une, leur milieu, l'autre
				const float32 *c = teintes[0].c, *q = teintes[1].c;
				const float32 m[3] = {0.5f * (c[0] + q[0]), 0.5f * (c[1] + q[1]), 0.5f * (c[2] + q[2])};
				NkString l = NkString("palette ") + NkTexEcrireCouleur(c) + NkString(" ") + NkTexEcrireCouleur(m);
				for (usize k = 1; k < teintes.Size() && k < 6; ++k)
					l = l + NkString(" ") + NkTexEcrireCouleur(teintes[k].c);
				Proposer(l);
			}

			// ── Une autre matiere, par-dessus (« avec du lierre », « ajoute du gravier ») ─
			for (usize i = 1; i < N; ++i) {
				const NkTexModele *m = pris[i] || coupe[i] ? nullptr : NkTexModeleProche(w[i].CStr());
				if (!m || m == base || Repond(w[i], "verni|laqu|glacis")) // une finition : l'eclat, deja dit par le lexique
					continue;
				bool lexique = false, lien = false;
				for (const Entree &e : kLexique)
					lexique = lexique || (Commence(e.commande, "couche ") && Repond(w[i], e.mots));
				for (usize j = i; j > 0 && j + 4 > i && !lexique; --j) {
					lien = lien || Repond(w[j - 1], "avec|couvert|recouv|parsem|envahi|plein|ajout|rajout|mets!|met!|pose");
					if (lien || coupe[j - 1] || (j < i && NkTexModeleProche(w[j - 1].CStr())))
						break;
				}
				if (lexique || !lien)
					continue;
				const char *motif = "taches";
				for (usize j = i + 1; j < N && j < i + 6; ++j)
					motif = Repond(w[j], "creux|fente|joint|fissure|interstice") ? "creux" : (Repond(w[j], "bord!|bords!|coin|arete") ? "aretes" : motif);
				Proposer(NkString("couche ") + w[i] + NkString(" matiere=") + NkString(m->cle) + NkString(" motif=") + NkString(motif) + NkString(" quantite=0.4"));
				pris[i] = true;
			}

			// ── Plus ou moins d'elements ────────────────────────────────────────────
			for (usize i = 0; i + 2 < N; ++i)
				if ((Est(w[i], "plus") || Est(w[i], "moins") || Est(w[i], "trop")) && (Est(w[i + 1], "de") || Est(w[i + 1], "d")) && Repond(w[i + 2], kElements)) {
					Proposer(NkString(Est(w[i], "plus") ? "variante nombre=2" : "variante nombre=0.5"));
					pris[i] = pris[i + 2] = true;
				}

			// ── Les adjectifs et les matieres ───────────────────────────────────────
			for (usize i = 0; i < N; ++i) {
				if (pris[i])
					continue;
				if (i + 1 < N && Repond(w[i], "tache!|taches!|trace!|traces!") && Repond(w[i + 1], "de!|d!"))
					continue; // « des taches de rouille » : la rouille est la matiere, les taches sont son dessin
				for (const Entree &e : kLexique) {
					if (!Repond(w[i], e.mots))
						continue;
					if (Commence(e.commande, "couche ") && creer) { // « une terre craquelee » : la matiere l'est deja
						NkString c2(w[i].CStr(), w[i].Length() > 6 ? 6 : w[i].Length());
						if ((base && Commence(base->cle, c2.CStr())) || ANoeud(doc, c2))
							break;
					}
					bool trop = false, fort = false, pas = false, assez = false, peu = false;
					usize a = i;
					for (; a > 0 && !coupe[a] && Repond(w[a - 1], "plus!|trop!|tres!|un!|peu!|moins!|assez!|pas!|tout!|toute!|tous!|toutes!|completement|totalement|entierement|bien!|et!|le!|la!|son!|sa!"); --a) {
						trop = trop || Est(w[a - 1], "trop") || Est(w[a - 1], "moins");
						fort = fort || Repond(w[a - 1], "completement|totalement|entierement|tres!|tout!|toute!|tous!|toutes!");
						pas = pas || Est(w[a - 1], "pas");
						assez = assez || Est(w[a - 1], "assez");
						peu = peu || Est(w[a - 1], "peu");
					}
					trop = (trop || pas) && !(pas && assez); // « pas assez brillant » en veut plus
					if (i + 1 < N && !coupe[i + 1] && (Est(w[i + 1], "trop") || Est(w[i + 1], "moins")))
						trop = true;
					if (e.matiere && a == i && !coupe[i] && !(i && Matiere(w[i - 1])))
					{ // « des joints clairs » : la clarte est celle des joints, et un joint est le FOND
						if (Repond(w[i - 1], "joint")) {
							const NkString j = JointDe(doc);
							Proposer((j.Empty() ? NkString("regler sortie couleur=") : NkString("regler ") + j + NkString(" fond=")) + NkString(Repond(w[i], "clair|pale") ? "#d8d2c4" : "#2b2825"));
						}
						break;
					}
					NkString l(trop && e.inverse[0] ? e.inverse : (fort && e.fort[0] ? e.fort : e.commande));
					if (l.Empty())
						break;
					const NkString::SizeType ou = l.Find(" quantite=", 0);
					if ((peu || (fort && !trop)) && ou != NkString::npos) { // « un peu sale » : moitie moins de taches ; « toute rouillee » : bien plus
						float32 x = 0.f;
						NkString v;
						const char *s = l.CStr() + ou + 10;
						for (; *s && *s != ' '; ++s)
							v.Append(*s);
						if (NkTexLireNombre(v.CStr(), x))
							l = NkString(l.CStr(), (usize)ou + 10u) + NkTexEcrireNombre(peu ? (x * 0.6f > 0.04f ? math::NkFloor(x * 60.f + 0.5f) / 100.f : x) : (x < 0.1f ? 2.f * x : (x * 2.5f > 0.75f ? 0.75f : math::NkFloor(x * 250.f + 0.5f) / 100.f))) + NkString(s);
					}
					Proposer(l);
					break;
				}
			}
		}

		bool NkTexIAMotConnu(const char *m, const char *phrase) {
			const NkString mot(m), p(phrase ? phrase : "");
			NkString nom, quoi;
			float32 c[3];
			bool su = NkTexIAMotVide(mot.CStr()) || Couleur(mot, nom, c) || NkTexModeleProche(mot.CStr()) || NkTexCoucheMotif(mot.CStr()) || NkTexIAImpossible(mot.CStr(), quoi) ||
					  Repond(mot, kElements) || Repond(mot, kVerbes) || Repond(mot, kOter) || (p.Length() && NkTexIACompose(p.CStr(), mot.CStr())) || Repond(mot, "enlev|retir|supprim|efface|joint|corrig|repar|fonc|completement|totalement|entierement|creux|bord!|bords!|couvert|recouv");
			for (const Entree &e : kLexique)
				su = su || Repond(mot, e.mots);
			return su;
		}

		void NkTexIAInconnus(const char *phrase, NkVector<NkString> &out) {
			out.Clear();
			const NkString p = NkTexIALirePhrase(phrase);
			NkString mot;
			bool usage = false; // « pour la chambre d'amis » : a quoi elle sert, pas ce qu'on voit
			for (const char *s = p.CStr();; ++s) {
				if ((*s >= 'a' && *s <= 'z') || (*s >= '0' && *s <= '9')) {
					mot.Append(*s);
					continue;
				}
				const bool su = NkTexIAMotConnu(mot.CStr(), p.CStr());
				usage = usage || Est(mot, "pour");
				if (!su && !usage)
					out.PushBack(mot);
				usage = usage && *s != ',' && *s != '.' && *s != ';';
				mot = NkString();
				if (!*s)
					return;
			}
		}

	} // namespace textures
} // namespace nkentseu
