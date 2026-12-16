// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexCouche.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// LA COUCHE (15/12/2026) : « ajoute de la rouille », « couverte de mousse », « un mur de
// briques ». Une phrase pour une personne, huit noeuds et douze liens dans le graphe : un
// petit modele s'y perd, et une personne aussi. Le verbe « couche » ecrit ces noeuds EN
// COMMANDES ORDINAIRES (NkTexDocument::Executer), groupes sous le nom de la couche : tout
// reste modifiable, et « retirer rouille » rend le document d'avant.
//
// LA QUANTITE EST MESUREE : « quantite=0.3 » couvre 30 % de la tuile, quel que soit le
// motif, parce que le seuil est le quantile du motif calcule ici (pas un reglage devine).

#include "NKTexture/NkTexDocument.h"

#include "NKCore/Text/NkSnprintf.h"
#include "NKMath/NkFunctions.h"
#include "NKThreading/NkMutex.h"

namespace nkentseu {
	namespace textures {

		namespace {
			/// La repartition des gris d'un motif : elle donne le seuil d'une quantite. Les huit dernieres sont retenues, sur
			/// tous les fils : l'editeur fait mesurer un masque d'avance, hors du fil de l'ecran, puis joue la commande.
			constexpr int32 kCases = 2048;
			struct Repartition {
					uint64 cle = 0;
					int32 n = 0;
					uint32 h[kCases] = {};
			};
			struct Retenues {
					threading::NkMutex verrou;
					Repartition r[8];
					uint32 mesures = 0;
			};
			Retenues &LesRetenues() {
				static Retenues s;
				return s;
			}
			/// La somme des lignes, pas leur suite : un document relu range ses noeuds autrement, et reste le meme.
			uint64 Empreinte(const NkString &texte, const NkString &noeud) {
				const uint64 kDepart = 1469598103934665603ull;
				uint64 somme = 0, x = kDepart;
				const NkString *const kDeux[] = {&texte, &noeud};
				for (const NkString *s : kDeux) {
					for (usize i = 0; i < s->Size(); ++i) {
						if ((*s)[i] == '\n') {
							somme += x ^ (x >> 29);
							x = kDepart;
						} else
							x = (x ^ (uint8)(*s)[i]) * 1099511628211ull;
					}
				}
				somme += (x ^ (x >> 31)) * 3u;
				return somme ? somme : 1u;
			}

			bool Est(const char *a, const char *b) {
				while (*a && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			struct Motif {
					const char *cle;
					const char *autres;		///< « a|b|c » : ce qu'on ecrit a la place
					bool structure;			///< un motif net (briques...) : il a son masque, pas de quantite
					float32 echelle;		///< quand elle n'est pas dite
			};
			const Motif kMotifs[] = {
				{"taches", "tache|bruit|nuage|nuages|plaques|plaque|salete|saletes|poussiere|spots", false, 5.f},
				{"rayures", "rayure|griffures|griffure|scratches|eraflures", false, 90.f},
				{"coulures", "coulure|coulees|coulee|trainees|fibres", false, 26.f},
				{"veines", "veine|veinures|veinure|filets|nervures|marbrures", false, 4.f},
				{"craquelures", "craquelure|fissures|fissure|cassures|crevasses|cracks|crack", false, 6.f},
				{"creux", "joints|joint|cavites|fentes|interstices", false, 10.f},
				{"aretes", "arete|bords|bord|coins|edges|usure", false, 8.f},
				{"grain", "grains|sable|bruit_fin", false, 120.f},
				{"points", "point|gouttes|goutte|graviers|gravier|clous|pois|cailloux", false, 12.f},
				{"briques", "brique|brick|bricks|mur", true, 4.f},
				{"carreaux", "carreau|dalles|dalle|tuiles", true, 4.f},
				{"quadrillage", "grille|joints_de_dalles|calepinage", true, 4.f}, // les joints seuls : des dalles dans une matiere pleine
				{"lames", "lame|planches|planche|lattes", true, 8.f},
				{"damier", "echiquier|cases", true, 8.f},
				{"bandes", "bande|lignes|rayures_droites|ondes", true, 8.f},
				{"cellules", "cellule|ecailles|pierres|paves|galets", true, 6.f},
				{"tissage", "tisse|trame|fils|toile", true, 64.f},
			};

			const Motif *Trouve(const char *mot) {
				const NkString m = NkTexNormalise(mot);
				if (m.Empty())
					return nullptr;
				for (const Motif &k : kMotifs) {
					if (Est(k.cle, m.CStr()))
						return &k;
					NkString un;
					for (const char *p = k.autres;; ++p) {
						if (*p && *p != '|') {
							un.Append(*p);
							continue;
						}
						if (un == m)
							return &k;
						un = NkString();
						if (!*p)
							break;
					}
				}
				return nullptr;
			}

			NkString Nombre3(float32 v) { // trois decimales suffisent, et se relisent dans un fichier
				return NkTexEcrireNombre(math::NkFloor(v * 1000.f + 0.5f) / 1000.f);
			}

			/// Les lignes de commandes : « @ » est le nom de la couche.
			struct Lignes {
					NkString t, nom;
					void Dit(const char *l, const char *a = "", const char *b = "", const char *c = "", const char *d = "") {
						const char *const morceaux[] = {l, a, b, c, d};
						for (const char *s : morceaux)
							for (; *s; ++s)
								if (*s == '@')
									t.Append(nom);
								else
									t.Append(*s);
						t.Append('\n');
					}
			};
		} // namespace

		uint32 NkTexCoucheMesures() {
			Retenues &su = LesRetenues();
			threading::NkScopedLockMutex verrou(su.verrou);
			return su.mesures;
		}
		const char *NkTexCoucheMotifs() {
			return "taches|rayures|coulures|veines|craquelures|creux|aretes|grain|points|briques|carreaux|quadrillage|lames|damier|bandes|cellules|tissage";
		}
		const char *NkTexCoucheMotif(const char *mot) {
			const Motif *m = Trouve(mot);
			return m ? m->cle : nullptr;
		}

		namespace {
			/// 1. LE MOTIF, et 2. LA QUANTITE : les noeuds qui donnent le masque d'une couche. `valeur` : la prise qui le porte.
			bool LignesMotif(const NkTexDocument &d, const Motif &mo, float32 e, float32 quantite, int32 graine, const NkString &haut, bool hautR,
							 Lignes &L, NkString &valeur, NkString &identite, NkString &rep) {
				const NkString G = NkTexEcrireNombre((float32)graine), G1 = NkTexEcrireNombre((float32)graine + 1.f);
				auto Entier = [](float32 v, float32 pas, float32 mini, float32 maxi) {
					v = pas * math::NkFloor(v / pas + 0.5f);
					return NkTexEcrireNombre(v < mini ? mini : (v > maxi ? maxi : v));
				};
				const NkString E = Entier(e, 1.f, 1.f, 256.f);

				// ── 1. LE MOTIF, et le noeud qui en porte la valeur ──────────────────
				valeur = NkString("@_motif");
				if (Est(mo.cle, "taches"))
					L.Dit("ajouter bruit @_motif octaves=6 echelle_x=", E.CStr(), (NkString(" echelle_y=") + E).CStr(), " graine=", G.CStr());
				else if (Est(mo.cle, "grain"))
					L.Dit("ajouter bruit @_motif octaves=2 echelle_x=", E.CStr(), (NkString(" echelle_y=") + E).CStr(), " graine=", G.CStr());
				else if (Est(mo.cle, "rayures"))
					L.Dit("ajouter bruit @_motif octaves=3 echelle_x=2 echelle_y=", E.CStr(), " graine=", G.CStr());
				else if (Est(mo.cle, "coulures"))
					L.Dit("ajouter bruit @_motif octaves=4 echelle_y=2 echelle_x=", E.CStr(), " graine=", G.CStr());
				else if (Est(mo.cle, "veines")) { // la ou un bruit passe par sa moyenne : de longs filets qui se croisent
					L.Dit("ajouter bruit @_bruit octaves=6 echelle_x=", E.CStr(), (NkString(" echelle_y=") + E).CStr(), " graine=", G.CStr());
					L.Dit("ajouter math @_ecart operation=difference b=0.5");
					L.Dit("ajouter niveaux @_motif blanc=0.25 sortie_bas=1 sortie_haut=0");
					L.Dit("relier @_bruit -> @_ecart.a");
					L.Dit("relier @_ecart -> @_motif.entree");
				} else if (Est(mo.cle, "craquelures")) { // le bord de cellules, tordu
					L.Dit("ajouter cellules @_cellules desordre=1 echelle_x=", E.CStr(), (NkString(" echelle_y=") + E).CStr(), " graine=", G.CStr());
					L.Dit("ajouter bruit @_bruit octaves=5 echelle_x=", Entier(2.f * e, 1.f, 1.f, 256.f).CStr(), (NkString(" echelle_y=") + Entier(2.f * e, 1.f, 1.f, 256.f)).CStr(), " graine=", G1.CStr());
					L.Dit("ajouter deformation @_tordu force=0.03");
					L.Dit("ajouter niveaux @_motif blanc=0.3 sortie_bas=1 sortie_haut=0");
					L.Dit("relier @_cellules.bords -> @_tordu.entree");
					L.Dit("relier @_bruit -> @_tordu.champ");
					L.Dit("relier @_tordu -> @_motif.entree");
				} else if (Est(mo.cle, "points")) {
					L.Dit("ajouter forme @_point taille=0.9");
					L.Dit("ajouter repartition @_motif taille=0.8 taille_alea=0.5 colonnes=", Entier(e, 1.f, 1.f, 64.f).CStr(), (NkString(" rangees=") + Entier(e, 1.f, 1.f, 64.f)).CStr(), " graine=", G.CStr());
					L.Dit("relier @_point.profil -> @_motif.motif");
				} else if (Est(mo.cle, "relief")) { // les hauts : la hauteur elle-meme
					L.Dit("ajouter niveaux @_motif");
					L.Dit("relier ", haut.CStr(), " -> @_motif.entree");
				} else if (Est(mo.cle, "occlusion")) { // ce que la lumiere atteint mal : sous la moyenne de ses voisins
					L.Dit("ajouter flou @_flou rayon=0.03");
					L.Dit("ajouter math @_motif operation=soustraire");
					L.Dit("relier ", haut.CStr(), " -> @_flou.entree");
					L.Dit("relier @_flou -> @_motif.a");
					L.Dit("relier ", haut.CStr(), " -> @_motif.b");
				} else if (Est(mo.cle, "creux") || Est(mo.cle, "aretes")) {
					if (!hautR) {
						rep.Append("le motif ");
						rep.Append(mo.cle);
						rep.Append(" lit le relief, et rien n'est relie a sortie.hauteur : prendre motif=taches, ou relier une hauteur d'abord.");
						return false;
					}
					const bool creux = Est(mo.cle, "creux");
					L.Dit("ajouter bruit @_bruit octaves=6 echelle_x=", E.CStr(), (NkString(" echelle_y=") + E).CStr(), " graine=", G.CStr());
					if (creux) {
						L.Dit("ajouter flou @_flou rayon=0.004");
						L.Dit("ajouter inverser @_relief_lu");
						L.Dit("relier ", haut.CStr(), " -> @_flou.entree");
						L.Dit("relier @_flou -> @_relief_lu.entree");
					} else { // pres d'une arete, la hauteur s'ecarte de sa moyenne voisine
						L.Dit("ajouter flou @_flou rayon=0.008");
						L.Dit("ajouter math @_ecart operation=difference");
						L.Dit("ajouter niveaux @_relief_lu blanc=0.3");
						L.Dit("relier ", haut.CStr(), " -> @_flou.entree");
						L.Dit("relier ", haut.CStr(), " -> @_ecart.a");
						L.Dit("relier @_flou -> @_ecart.b");
						L.Dit("relier @_ecart -> @_relief_lu.entree");
					}
					L.Dit("ajouter math @_motif operation=moyenne");
					L.Dit("relier @_relief_lu -> @_motif.a");
					L.Dit("relier @_bruit -> @_motif.b");
				} else if (Est(mo.cle, "briques")) { // une brique est trois fois plus longue que haute
					L.Dit("ajouter briques @_motif joint=0.012 adouci=0.004 colonnes=", Entier(e, 1.f, 1.f, 64.f).CStr(), (NkString(" rangees=") + Entier(3.f * e, 2.f, 2.f, 128.f)).CStr(), " graine=", G.CStr());
					valeur = NkString("@_motif.masque");
					identite = NkString("@_motif.identite");
				} else if (Est(mo.cle, "carreaux")) {
					L.Dit("ajouter briques @_motif decalage=0 joint=0.006 adouci=0.002 colonnes=", Entier(e, 1.f, 1.f, 128.f).CStr(), (NkString(" rangees=") + Entier(e, 1.f, 1.f, 128.f)).CStr(), " graine=", G.CStr());
					valeur = NkString("@_motif.masque");
					identite = NkString("@_motif.identite");
				} else if (Est(mo.cle, "quadrillage")) {
					L.Dit("ajouter briques @_motif decalage=0 joint=0.006 adouci=0.002 colonnes=", Entier(e, 1.f, 1.f, 128.f).CStr(), (NkString(" rangees=") + Entier(e, 1.f, 1.f, 128.f)).CStr(), " graine=", G.CStr());
					L.Dit("ajouter inverser @_masque");
					L.Dit("relier @_motif.masque -> @_masque.entree");
					valeur = NkString("@_masque");
				} else if (Est(mo.cle, "lames")) {
					L.Dit("ajouter briques @_motif sens=vertical rangees=2 decalage=0.37 decalage_alea=0.2 joint=0.004 adouci=0.003 colonnes=", Entier(e, 1.f, 1.f, 128.f).CStr(), " graine=", G.CStr());
					valeur = NkString("@_motif.masque");
					identite = NkString("@_motif.identite");
				} else if (Est(mo.cle, "damier"))
					L.Dit("ajouter damier @_motif colonnes=", Entier(e, 2.f, 2.f, 256.f).CStr(), " rangees=", Entier(e, 2.f, 2.f, 256.f).CStr());
				else if (Est(mo.cle, "bandes"))
					L.Dit("ajouter onde @_motif profil=creneau repeter_x=", E.CStr());
				else if (Est(mo.cle, "tissage")) {
					L.Dit("ajouter tissage @_motif fils_x=", Entier(e, 4.f, 4.f, 256.f).CStr(), (NkString(" fils_y=") + Entier(e, 4.f, 4.f, 256.f)).CStr(), " graine=", G.CStr());
					valeur = NkString("@_motif.hauteur");
				} else { // cellules : le bord des cellules fait le joint
					L.Dit("ajouter cellules @_motif echelle_x=", E.CStr(), (NkString(" echelle_y=") + E).CStr(), " graine=", G.CStr());
					L.Dit("ajouter seuil @_masque bas=0.03 haut=0.1");
					L.Dit("relier @_motif.bords -> @_masque.entree");
					valeur = NkString("@_masque");
					identite = NkString("@_motif.identite");
				}

				// ── 2. LA QUANTITE : le seuil est le quantile du motif, mesure ici ───
				if (!mo.structure && quantite < 0.999f) {
					NkTexDocument essai; // le motif d'une couche peut lire la hauteur du document
					NkString r, t0;
					d.Ecrire(t0);
					essai.Lire(t0.CStr());
					NkTexCartes ca;
					const NkTexImage *im = nullptr;
					NkString nm = L.nom;
					nm.Append("_motif");
					bool pret = !essai.ExecuterTexte(L.t.CStr(), r);
					if (pret) { // la sortie d'essai ne lit que le motif : une pile de calques ne se recalcule pas pour un masque
						static const char *const kPrises[] = {"couleur", "rugosite", "metal", "hauteur", "occlusion", "normale"};
						NkString muet;
						for (const char *q : kPrises)
							essai.Executer((NkString("delier sortie.") + NkString(q)).CStr(), muet);
						pret = essai.Executer((NkString("relier ") + nm + NkString(" -> sortie.couleur")).CStr(), r);
					}
					NkString t1;
					essai.Ecrire(t1, false);
					Repartition m;
					m.cle = Empreinte(t1, nm);
					Retenues &su = LesRetenues();
					if (pret) {
						threading::NkScopedLockMutex verrou(su.verrou);
						for (const Repartition &q : su.r)
							if (q.cle == m.cle)
								m = q;
					}
					if (!m.n) {
						if (pret && essai.Calculer(256, ca, &r))
							im = essai.calcul.ImageDe(essai.Trouve(nm.CStr()));
						if (!im) {
							rep.Append("couche impossible : ");
							rep.Append(r);
							return false;
						}
						m.n = im->w * im->h;
						for (int32 y = 0; y < im->h; ++y)
							for (int32 x = 0; x < im->w; ++x) {
								const int32 k = (int32)(im->Gris(x, y) * (float32)kCases);
								++m.h[(usize)(k < 0 ? 0 : (k >= kCases ? kCases - 1 : k))];
							}
						threading::NkScopedLockMutex verrou(su.verrou);
						su.r[su.mesures++ % 8u] = m;
					}
					const uint32 *const h = m.h;
					const int32 n = m.n;
					auto Quantile = [&](float32 q) {
						const uint32 but = (uint32)(q * (float32)n);
						uint32 s2 = 0;
						for (int32 k = 0; k < kCases; ++k)
							if ((s2 += h[(usize)k]) > but)
								return ((float32)k + 0.5f) / (float32)kCases;
						return 1.f;
					};
					const float32 t = Quantile(1.f - quantite);
					float32 doux = 0.12f * (Quantile(0.9f) - Quantile(0.1f)); // un bord net, qui garde sa dentelle
					doux = doux < 0.002f ? 0.002f : doux;
					L.Dit("ajouter seuil @_masque bas=", Nombre3(t - doux).CStr(), " haut=", Nombre3(t + doux).CStr());
					L.Dit("relier @_motif -> @_masque.entree");
					valeur = NkString("@_masque");
				}
				return true;
			}
		} // namespace

		bool NkTexMasqueTexte(const NkTexDocument &d, const char *nom, const char *motif, float32 quantite, float32 echelle, int32 graine,
							  const char *hauteur, const char *occlusion, NkString &lignes, NkString &valeur, NkString &rep) {
			static const Motif kRelief{"relief", "", false, 1.f}, kOcclusion{"occlusion", "", false, 1.f};
			const NkString voulu = NkTexNormalise(motif);
			const Motif *mo = Est(voulu.CStr(), "relief") ? &kRelief : Est(voulu.CStr(), "occlusion") ? &kOcclusion : Trouve(motif);
			if (!mo) {
				rep.Append("masque inconnu « ");
				rep.Append(motif);
				rep.Append(" ». Permis : aucun|relief|occlusion|");
				rep.Append(NkTexCoucheMotifs());
				return false;
			}
			if ((mo == &kRelief || (mo == &kOcclusion && !occlusion[0])) && !hauteur[0]) {
				rep.Append("le masque ");
				rep.Append(mo->cle);
				rep.Append(" lit le relief, et rien dessous n'en a : prendre un motif (taches), ou donner d'abord du relief a un calque plus bas.");
				return false;
			}
			Lignes L;
			L.nom = NkString(nom);
			NkString identite;
			if (!LignesMotif(d, *mo, echelle > 0.f ? echelle : mo->echelle, quantite, graine, NkString(mo == &kOcclusion && occlusion[0] ? occlusion : hauteur), hauteur[0] != 0, L, valeur, identite, rep))
				return false;
			if (!mo->structure && quantite >= 0.999f)
				valeur = NkString(); // tout est couvert
			for (const char *p = valeur.CStr(); *p && valeur.CStr()[0] == '@'; ++p) { // « @ » se lit maintenant
				valeur = L.nom + NkString(valeur.CStr() + 1);
				break;
			}
			if (!valeur.Empty())
				lignes.Append(L.t);
			return true;
		}

		bool NkTexCoucheTexte(const NkTexDocument &d, const NkTexCouche &c, NkString &lignes, NkString &rep) {
			const Motif *mo = Trouve(c.motif.CStr());
			if (!mo) {
				rep.Append("motif inconnu « ");
				rep.Append(c.motif);
				rep.Append(" ». Permis : ");
				rep.Append(NkTexCoucheMotifs());
				return false;
			}
			const NkTexModele *matiere = c.matiere.Empty() ? nullptr : NkTexTrouveModele(c.matiere.CStr());
			if (!matiere && !c.aCouleur && c.rugosite < 0.f && c.metal < 0.f && !c.aRelief) {
				rep.Append("une couche change au moins une chose : couleur=#rrggbb, rugosite=0.9, metal=1, relief=0.3, ou matiere=<un modele>");
				return false;
			}
			const graph::NkNodeGraph &g = d.Graphe();
			const graph::NkNodeId so = d.Trouve("sortie");
			const graph::NkNode *s = g.Find(so);

			// Ce qui alimente une carte de la sortie : « noeud.prise », ou une constante.
			auto Source = [&](const char *carte, const char *defaut, bool &reliee) {
				const graph::NkLink *l = g.IncomingOf(so, s->FindSocket(carte, graph::NkSocketDir::Input));
				reliee = l != nullptr;
				if (l) {
					const graph::NkNode *n = g.Find(l->fromNode);
					NkString o = n->label;
					o.Append(".");
					o.Append(n->sockets[(usize)l->fromSocket].name);
					return o;
				}
				const graph::NkGraphValue *v = g.SocketDefault(so, carte, graph::NkSocketDir::Input);
				if (v && v->IsSet())
					return v->numbers.Size() >= 3 ? NkTexEcrireCouleur(v->numbers.Data()) : NkTexEcrireNombre(v->numbers[0]);
				return NkString(defaut);
			};
			bool coulR = false, rugR = false, metR = false, hautR = false;
			const NkString coul = Source("couleur", "0.5", coulR), rug = Source("rugosite", "0.5", rugR), met = Source("metal", "0", metR), haut = Source("hauteur", "0.5", hautR);

			Lignes L;
			{ // un nom libre, pour le noeud comme pour ses voisins
				const NkString voulu = c.nom.Empty() ? NkString(mo->cle) : c.nom;
				L.nom = voulu;
				auto Pris = [&](const NkString &n) {
					NkString m = n;
					m.Append("_motif");
					return d.Trouve(n.CStr()) != graph::NK_NODE_INVALID || d.Trouve(m.CStr()) != graph::NK_NODE_INVALID;
				};
				for (uint32 i = 2; Pris(L.nom); ++i) {
					char b[96];
					NkSnprintf(b, sizeof(b), "%s%u", voulu.CStr(), i);
					L.nom = NkString(b);
				}
			}
			const int32 graine = c.graine >= 0 ? c.graine : 300 + 17 * (int32)g.NodeCount();
			auto Entier = [](float32 v, float32 pas, float32 mini, float32 maxi) {
				v = pas * math::NkFloor(v / pas + 0.5f);
				return NkTexEcrireNombre(v < mini ? mini : (v > maxi ? maxi : v));
			};
			const float32 e = c.echelle > 0.f ? c.echelle : mo->echelle;
			const NkString G1 = NkTexEcrireNombre((float32)graine + 1.f);
			NkString valeur, identite;
			if (!LignesMotif(d, *mo, e, c.quantite, graine, haut, hautR, L, valeur, identite, rep))
				return false;
			const bool plein = !mo->structure && c.quantite >= 0.999f;
			if (plein)
				L.t = NkString(); // tout est couvert : le motif ne servirait a personne
			auto Poser = [&](const char *noeud, const NkString &source, bool reliee, const char *carte) {
				// l'ancienne source devient le fond de la couche
				NkString f("relier ");
				if (reliee)
					f.Append(source);
				else {
					f = NkString("regler ");
					f.Append(noeud);
					f.Append(" fond=");
					f.Append(source);
					L.Dit(f.CStr());
				}
				if (reliee)
					L.Dit(f.CStr(), " -> ", noeud, ".fond");
				if (!plein)
					L.Dit("relier ", valeur.CStr(), " -> ", noeud, ".masque");
				L.Dit("relier ", noeud, " -> sortie.", carte);
			};

			// ── 3 bis. UNE VRAIE MATIERE : le modele de la bibliotheque, entier, sous le masque ──
			if (matiere) {
				NkTexDocument md; // a part, pour recevoir d'abord sa couleur et son echelle
				NkString r, t;
				md.Executer((NkString("modele ") + c.matiere).CStr(), r);
				if (c.aCouleur) {
					float32 a[3], b[3];
					for (int32 k = 0; k < 3; ++k) {
						a[k] = c.couleur[k] * 0.55f;
						b[k] = c.couleur[k] * 1.5f > 1.f ? 1.f : c.couleur[k] * 1.5f;
					}
					md.Executer((NkString("palette ") + NkTexEcrireCouleur(a) + NkString(" ") + NkTexEcrireCouleur(c.couleur) + NkString(" ") + NkTexEcrireCouleur(b)).CStr(), r);
				}
				md.Ecrire(t, false);
				// ses noeuds changent de nom (« lierre_m_feuille ») ; ce qui allait a sa sortie est garde a part
				NkString vers[4], fixes[4];
				static const char *const kCartes[4] = {"couleur", "rugosite", "metal", "hauteur"};
				const char *p = t.CStr();
				while (*p) {
					NkVector<NkString> w;
					NkString mot;
					bool dedans = false;
					for (; *p && *p != '\n'; ++p) {
						dedans = *p == '"' ? !dedans : dedans;
						if (*p == ' ' && !dedans) {
							w.PushBack(mot);
							mot = NkString();
						} else
							mot.Append(*p);
					}
					w.PushBack(mot);
					if (*p)
						++p;
					const bool ajoute = Est(w[0].CStr(), "ajouter"), regle = Est(w[0].CStr(), "regler"), relie = Est(w[0].CStr(), "relier");
					if (w.Size() < 3 || (!ajoute && !regle && !relie))
						continue;
					if ((regle && Est(w[1].CStr(), "sortie")) || (ajoute && Est(w[1].CStr(), "sortie"))) {
						for (usize k = 2; k < w.Size(); ++k)
							for (int32 q = 0; q < 4; ++q) {
								const NkString cle = NkString(kCartes[q]) + NkString("=");
								if (w[k].StartsWith(cle.CStr()))
									fixes[q] = NkString(w[k].CStr() + cle.Length());
							}
						continue;
					}
					const NkString pre = L.nom + NkString("_m_");
					if (relie) {
						if (w.Size() < 4)
							continue;
						bool sortie = false;
						for (int32 q = 0; q < 4; ++q)
							if (w[3] == NkString("sortie.") + NkString(kCartes[q])) {
								vers[q] = pre + w[1];
								sortie = true;
							}
						if (sortie || w[3].StartsWith("sortie"))
							continue;
						L.Dit("relier ", (pre + w[1]).CStr(), " -> ", (pre + w[3]).CStr());
						continue;
					}
					NkString l = ajoute ? w[0] + NkString(" ") + w[1] + NkString(" ") + pre + w[2] : w[0] + NkString(" ") + pre + w[1];
					for (usize k = ajoute ? 3 : 2; k < w.Size(); ++k)
						l = l + NkString(" ") + w[k];
					L.Dit(l.CStr());
				}
				if (c.rugosite >= 0.f) {
					vers[1] = NkString();
					fixes[1] = Nombre3(c.rugosite);
				}
				static const char *const kNoeuds[4] = {"@", "@_rugosite", "@_metal", "@_relief"};
				const NkString *const sources[4] = {&coul, &rug, &met, &haut};
				const bool reliees[4] = {coulR, rugR, metR, hautR};
				for (int32 q = 0; q < 4; ++q) {
					if (q == 2 && vers[q].Empty() && fixes[q].Empty() && !metR && Est(met.CStr(), "0"))
						continue; // ni l'une ni l'autre n'est du metal
					if (vers[q].Empty())
						L.Dit("ajouter melange ", kNoeuds[q], " dessus=", fixes[q].Empty() ? (q == 2 ? "0" : "0.5") : fixes[q].CStr());
					else {
						L.Dit("ajouter melange ", kNoeuds[q]);
						L.Dit("relier ", vers[q].CStr(), " -> ", kNoeuds[q], ".dessus");
					}
					Poser(kNoeuds[q], *sources[q], reliees[q], kCartes[q]);
				}
			}

			// ── 3. LES CARTES ────────────────────────────────────────────────────
			const bool relief = matiere ? false : c.aRelief ? c.relief != 0.f : (mo->structure && !hautR);
			NkString grains("@_nuance");
			if (!matiere && (c.aCouleur || relief)) { // la couche n'est pas un aplat : un bruit la fait vivre
				const NkString F = Entier(mo->structure ? 8.f * e : 3.f * e, 1.f, 4.f, 64.f); // au-dela, la nuance devient une neige d'ecran
				L.Dit("ajouter bruit ", identite.Empty() ? "@_nuance" : "@_grain", (NkString(" octaves=5 echelle_x=") + F).CStr(), (NkString(" echelle_y=") + F).CStr(), (NkString(" graine=") + G1).CStr());
				if (!identite.Empty()) { // chaque brique a son ton
					grains = NkString("@_grain");
					L.Dit("ajouter math @_nuance operation=moyenne");
					L.Dit("relier ", identite.CStr(), " -> @_nuance.a");
					L.Dit("relier @_grain -> @_nuance.b");
				}
			}
			if (!matiere && c.aCouleur) {
				float32 a[3], b[3];
				for (int32 k = 0; k < 3; ++k) {
					a[k] = c.couleur[k] * 0.58f;
					b[k] = c.couleur[k] * 1.36f;
				}
				L.Dit("ajouter rampe @_teinte arrets=\"0.25 ", NkTexEcrireCouleur(a).CStr(), "; 0.75 ", NkTexEcrireCouleur(b).CStr(), "\"");
				L.Dit("ajouter melange @", c.opacite < 1.f ? " opacite=" : "", c.opacite < 1.f ? Nombre3(c.opacite).CStr() : "");
				L.Dit("relier @_nuance -> @_teinte.entree");
				L.Dit("relier @_teinte -> @.dessus");
				Poser("@", coul, coulR, "couleur");
			}
			if (!matiere && c.rugosite >= 0.f) {
				L.Dit("ajouter melange @_rugosite dessus=", Nombre3(c.rugosite).CStr());
				Poser("@_rugosite", rug, rugR, "rugosite");
			}
			const bool metalDessous = metR || !Est(met.CStr(), "0");
			if (!matiere && (c.metal >= 0.f || (metalDessous && c.aCouleur))) { // une rouille sur un metal n'est plus du metal
				L.Dit("ajouter melange @_metal dessus=", Nombre3(c.metal >= 0.f ? c.metal : 0.f).CStr());
				Poser("@_metal", met, metR, "metal");
			}
			if (relief) {
				const float32 r = c.aRelief ? c.relief : 0.6f;
				L.Dit("ajouter melange @_relief mode=", r < 0.f ? "soustraire" : "ajouter", " opacite=", Nombre3(r < 0.f ? -r : r).CStr());
				L.Dit("relier ", grains.CStr(), " -> @_relief.dessus");
				Poser("@_relief", haut, hautR, "hauteur");
			}

			// ── 4. LE GROUPE : la couche se lit, et se retire, d'un nom ──────────
			NkTexDocument fini;
			NkString r, t0;
			d.Ecrire(t0);
			fini.Lire(t0.CStr());
			if (fini.ExecuterTexte(L.t.CStr(), r)) {
				rep.Append("couche impossible : ");
				rep.Append(r);
				return false;
			}
			NkString groupe("grouper \"@\"");
			for (uint32 i = 0; i < fini.Graphe().RawNodeCount(); ++i) {
				const graph::NkNode *n = fini.Graphe().RawNodeAt(i);
				if (n && n->alive && d.Trouve(n->label.CStr()) == graph::NK_NODE_INVALID) {
					groupe.Append(" ");
					groupe.Append(n->label);
				}
			}
			L.Dit(groupe.CStr());
			lignes.Append(L.t);
			return true;
		}

	} // namespace textures
} // namespace nkentseu
