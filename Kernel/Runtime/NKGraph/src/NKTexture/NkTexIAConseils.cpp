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
				{"grossi|gros!|grosse!|grosses!|large", "variante taille=2", "variante taille=0.5", "variante taille=3", false},
				{"fin!|fine!|fins!|fines!|petit", "variante taille=0.5", "variante taille=2", "variante taille=0.33", false},
				{"relief|profond", "variante relief=2", "variante relief=0.5", "variante relief=3", false},
				{"use!|usee!|uses!|usees!|usure|abim|erafl", "couche usure motif=aretes couleur=#9a8c78 quantite=0.15 rugosite=0.8", "", "", false},
				{"sale!|sales!|salete|crass|poussier", "couche salete motif=taches couleur=#8c8064 quantite=0.2 rugosite=0.95", "", "", false},
				{"rouill", "couche rouille motif=taches couleur=#8a4520 quantite=0.25 rugosite=0.9", "", "", false},
				{"mousse", "couche mousse motif=creux couleur=#4f6630 quantite=0.35 rugosite=0.95 relief=0.2", "", "", false},
				{"lichen", "couche lichen motif=taches couleur=#a9a35c quantite=0.2 rugosite=0.95", "", "", false},
				{"neige|givre", "couche neige motif=creux couleur=#eef3f7 quantite=0.35 rugosite=0.8", "", "", false},
				{"raye!|rayee!|rayes!|rayees!|rayure|griff", "couche rayures motif=rayures couleur=#d8d8d4 quantite=0.1 rugosite=0.6", "", "", false},
				{"coulure|couler|ruissel|humid|suint", "couche coulures motif=coulures couleur=#2a2823 quantite=0.25 rugosite=0.5", "", "", false},
				{"brique", "couche briques motif=briques couleur=#9a4630 quantite=0.85 echelle=4 rugosite=0.9 relief=0.5", "", "", false},
				{"annul|defais|defaire", "annuler", "", "", false},
			};
			const char *const kElements = "lame|carreau|pierre|fil!|fils!|brique|planche|cellule|perle|feuille|brin|maille|element|motif|galet";
			/// Des noms qui sont d'abord une matiere : une couleur seulement apres un nom de couleur.
			const char *const kMatieres = "mousse!|rouille!|rust!|terre!|sable!|sand!|brique!|cuivre!|bronze!|or!|gold!|argent!|silver!|creme!|chocolat!";

			/// Le nom de couleur que porte `m` au feminin ou au pluriel ; rend faux si ce n'en est pas un.
			bool Couleur(const NkString &m, NkString &nom, float32 c[3]) {
				NkString e = m;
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
		} // namespace

		void NkTexIAConseils(const NkTexDocument &doc, const char *demande, NkVector<NkString> &out) {
			out.Clear();
			const graph::NkNodeGraph &g = doc.Graphe();
			const NkString p = NkTexNormalise(demande);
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
				if (!Repond(w[i], "enlev|retir|supprim|efface|ote!|otes!|oter!|sans!|gomme"))
					continue;
				for (usize j = i + 1; j < N && j < i + 5 && !coupe[j]; ++j) {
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
					}
				}
			}

			// ── Les couleurs nommees ────────────────────────────────────────────────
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
				const bool tout = a == 0 || coupe[a] || Est(w[a - 1], "en") || Est(w[a - 1], "et") || Matiere(w[a - 1]);
				NkString l;
				if (tout) {
					float32 s[3], h[3];
					NkTexTeinter(c, 0.f, 1.f, 0.55f, s);
					NkTexTeinter(c, 0.f, 1.f, 1.5f, h);
					for (float32 &x : h)
						x = x > 1.f ? 1.f : x;
					l = NkString("palette ") + NkTexEcrireCouleur(s) + NkString(" ") + NkTexEcrireCouleur(c) + NkString(" ") + NkTexEcrireCouleur(h);
					Proposer(l);
				} else {
					// la couleur va a la couche que le meme mot propose (« briques rouges ») ou s'annonce seule
					l = NkString("couche ") + w[a - 1] + NkString(" motif=taches couleur=") + NkTexEcrireCouleur(c) + NkString(" quantite=0.25");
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
				for (const Entree &e : kLexique) {
					if (!Repond(w[i], e.mots))
						continue;
					bool trop = false, fort = false;
					usize a = i;
					for (; a > 0 && !coupe[a] && Repond(w[a - 1], "plus!|trop!|tres!|un!|peu!|moins!|assez!|completement|totalement|entierement|bien!|et!|le!|la!|son!|sa!"); --a) {
						trop = trop || Est(w[a - 1], "trop") || Est(w[a - 1], "moins");
						fort = fort || Repond(w[a - 1], "completement|totalement|entierement|tres!");
					}
					if (i + 1 < N && !coupe[i + 1] && (Est(w[i + 1], "trop") || Est(w[i + 1], "moins")))
						trop = true;
					if (e.matiere && a == i && !coupe[i] && !(i && Matiere(w[i - 1])))
					{ // « des joints clairs » : la clarte est celle des joints, et un joint est le FOND
						if (Repond(w[i - 1], "joint"))
							Proposer(NkString("regler sortie couleur=") + NkString(Repond(w[i], "clair|pale") ? "#d8d2c4" : "#2b2825"));
						break;
					}
					Proposer(NkString(trop && e.inverse[0] ? e.inverse : (fort && e.fort[0] ? e.fort : e.commande)));
					break;
				}
			}
		}

	} // namespace textures
} // namespace nkentseu
