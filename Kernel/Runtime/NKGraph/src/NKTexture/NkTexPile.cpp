// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexPile.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// La pile de calques : la lire dans le graphe, l'y écrire (voir NkTexPile.h).
//
// ÉCRIRE, C'EST REFAIRE LES FILS. Toute commande lit la pile, change la LISTE, puis Ecrire() reprend chaque carte
// depuis la base : fond du premier calque, fond du second..., sortie. Ajouter, ranger, sortir d'un dossier et retirer
// n'ont donc pas chacun leur façon de recoudre un graphe.

#include "NKTexture/NkTexPile.h"
#include "NKTexture/NkTexReglages.h"

namespace nkentseu {
	namespace textures {

		using graph::NK_NODE_INVALID;
		using graph::NkGraphValue;
		using graph::NkNode;
		using graph::NkNodeGraph;
		using graph::NkNodeId;
		using graph::NkSocketDir;

		namespace {
			int32 sMutation = 0;
			const char *const kCanaux[NK_TEX_CANAUX] = {"couleur", "rugosite", "metal", "hauteur", "occlusion"};
			const char *const kSuffixes[NK_TEX_CANAUX] = {"", "_rugosite", "_metal", "_relief", "_occlusion"}; ///< les noms de la « couche »
			const char *const kFiltres = "teinte|niveaux|flou|inverser|seuil|rampe|mosaique|transformer";

			bool Est(const char *a, const char *b) {
				while (*a && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}
			NkString NomPropre(const char *s) {
				const NkString n = NkTexNormalise(s);
				NkString o;
				for (const char *p = n.CStr(); *p; ++p)
					o.Append(((*p >= 'a' && *p <= 'z') || (*p >= '0' && *p <= '9')) ? *p : '_');
				return o;
			}
			/// Le rang de `mot` dans « a|b|c » ; -1 : il n'y est pas.
			int32 RangListe(const char *liste, const char *mot) {
				NkString un;
				int32 i = 0;
				for (const char *p = liste;; ++p) {
					if (*p && *p != '|') {
						un.Append(*p);
						continue;
					}
					if (Est(un.CStr(), mot))
						return i;
					++i;
					un = NkString();
					if (!*p)
						return -1;
				}
			}
			NkString MotListe(const char *liste, int32 rang) {
				NkString un;
				for (const char *p = liste;; ++p) {
					if (*p && *p != '|') {
						un.Append(*p);
						continue;
					}
					if (!rang-- || !*p)
						return un;
					un = NkString();
				}
			}

			// ── LES RÉGLAGES MUETS DU « melange » ────────────────────────────────
			const NkTexReglage &Reglage(const char *nom) {
				static const NkTexNature *m = NkTexTrouveNature("melange");
				return m->reglages[m->TrouveReglage(nom)];
			}
			float32 LireNombre(const NkNodeGraph &g, NkNodeId n, const char *nom) {
				const NkGraphValue *v = g.FindProp(n, nom);
				return v && v->numbers.Size() ? v->numbers[0] : Reglage(nom).defaut;
			}
			bool LireOui(const NkNodeGraph &g, NkNodeId n, const char *nom) {
				const NkGraphValue *v = g.FindProp(n, nom);
				return !v || !Est(v->text.CStr(), "non");
			}
			NkString LireTexte(const NkNodeGraph &g, NkNodeId n, const char *nom) {
				const NkGraphValue *v = g.FindProp(n, nom);
				return v ? v->text : NkString();
			}
			// À leur défaut, ils s'effacent : fermer puis rouvrir l'œil rend le document d'avant, au caractère près.
			void PoserNombre(NkNodeGraph &g, NkNodeId n, const char *nom, float32 v) {
				if (v == Reglage(nom).defaut)
					g.RemoveProp(n, nom);
				else
					g.SetProp(n, nom, graph::NkValueReal(g.FindType(NK_TT_REEL), v));
			}
			void PoserTexte(NkNodeGraph &g, NkNodeId n, const char *nom, const NkString &v, const char *defaut) {
				if (Est(v.CStr(), defaut))
					g.RemoveProp(n, nom);
				else
					g.SetProp(n, nom, graph::NkValueText(g.FindType(NK_TT_TEXTE), v.CStr()));
			}
			void PoserOui(NkNodeGraph &g, NkNodeId n, const char *nom, bool oui) {
				PoserTexte(g, n, nom, NkString(oui ? "oui" : "non"), "oui");
			}

			// ── CE QUI ALIMENTE UNE PRISE ────────────────────────────────────────
			struct Source {
					NkNodeId de = NK_NODE_INVALID;
					NkString prise;
					float32 v[3] = {0.f, 0.f, 0.f};
					uint32 n = 1; ///< 1 : un gris, 3 : une couleur
			};
			Source Gris(float32 x) {
				Source s;
				s.v[0] = s.v[1] = s.v[2] = x;
				return s;
			}
			Source Fil(NkNodeId de, const char *prise) {
				Source s;
				s.de = de;
				s.prise = NkString(prise);
				return s;
			}
			Source SourceDe(const NkNodeGraph &g, NkNodeId id, const char *entree) {
				const NkNode *n = g.Find(id);
				const NkTexNature *nat = NkTexTrouveNature(n->type.CStr());
				if (const graph::NkLink *l = g.IncomingOf(id, n->FindSocket(entree, NkSocketDir::Input)))
					return Fil(l->fromNode, g.Find(l->fromNode)->sockets[(usize)l->fromSocket].name.CStr());
				Source s = Gris(nat->entrees[nat->TrouveEntree(entree)].defaut);
				if (const NkGraphValue *v = g.SocketDefault(id, entree, NkSocketDir::Input))
					if (v->IsSet() && v->numbers.Size()) {
						s.n = v->numbers.Size() >= 3 ? 3u : 1u;
						for (uint32 k = 0; k < 3; ++k)
							s.v[k] = v->numbers[(usize)(s.n == 3 ? k : 0)];
					}
				return s;
			}
			void Debrancher(NkNodeGraph &g, NkNodeId id, const char *entree) {
				if (const graph::NkLink *l = g.IncomingOf(id, g.Find(id)->FindSocket(entree, NkSocketDir::Input)))
					g.Disconnect(l->id);
			}
			bool Brancher(NkNodeGraph &g, NkNodeId id, const char *entree, const Source &s) {
				Debrancher(g, id, entree);
				if (s.de != NK_NODE_INVALID)
					return g.Connect(s.de, s.prise.CStr(), id, entree) == graph::NkLinkError::Ok;
				const NkTexNature *nat = NkTexTrouveNature(g.Find(id)->type.CStr());
				const NkTexPrise &p = nat->entrees[nat->TrouveEntree(entree)];
				NkGraphValue v; // la valeur du catalogue ne s'écrit pas : le document d'avant le calque revient au caractère près
				if (s.n == 3 && p.couleur)
					v = graph::NkValueVec(g.FindType(NK_TT_COULEUR), s.v, 3);
				else {
					const float32 gris = s.n == 3 ? 0.2126f * s.v[0] + 0.7152f * s.v[1] + 0.0722f * s.v[2] : s.v[0];
					if (gris != p.defaut)
						v = graph::NkValueReal(g.FindType(NK_TT_GRIS), gris);
				}
				g.SetSocketDefault(id, entree, NkSocketDir::Input, v);
				return true;
			}

			// ── « CE QU'IL Y A DESSOUS » ─────────────────────────────────────────
			/// La carte que cette entrée lit sous son calque ; -1 : elle ne suit pas la pile.
			int32 Suit(const NkNodeGraph &g, NkNodeId id, const char *entree) {
				const NkString t = LireTexte(g, id, NK_TP_DESSOUS);
				NkString cle, val;
				bool droite = false;
				for (const char *p = t.CStr();; ++p) {
					if (*p && *p != ' ') {
						if (*p == '=')
							droite = true;
						else
							(droite ? val : cle).Append(*p);
						continue;
					}
					if (Est(cle.CStr(), entree))
						return NkTexCanalDe(val.CStr());
					cle = val = NkString();
					droite = false;
					if (!*p)
						return -1;
				}
			}
			void Noter(NkNodeGraph &g, NkNodeId id, const char *entree, uint32 q) {
				if (Suit(g, id, entree) >= 0)
					return;
				const NkString t = LireTexte(g, id, NK_TP_DESSOUS);
				g.SetProp(id, NK_TP_DESSOUS, graph::NkValueText(g.FindType(NK_TT_TEXTE), (t + NkString(t.Empty() ? "" : " ") + NkString(entree) + NkString("=") + NkString(kCanaux[q])).CStr()));
			}

			// ── LIRE ─────────────────────────────────────────────────────────────
			NkNodeId LaSortie(const NkNodeGraph &g) {
				for (uint32 i = 0; i < g.RawNodeCount(); ++i)
					if (const NkNode *n = g.RawNodeAt(i))
						if (n->alive && Est(n->type.CStr(), "sortie"))
							return n->id;
				return NK_NODE_INVALID;
			}
			/// Les nœuds d'un groupe, sauf la sortie. `f` peut changer le graphe.
			template <class F>
			void Membres(const NkNodeGraph &g, const NkString &titre, F f) {
				const NkString lui = NomPropre(titre.CStr());
				for (uint32 k = 0; k < g.RawNodeCount(); ++k) {
					const NkNode *n = g.RawNodeAt(k);
					const NkGraphValue *gr = n && n->alive ? g.FindProp(n->id, NK_TP_GROUPE) : nullptr;
					if (gr && NomPropre(gr->text.CStr()) == lui && !Est(n->type.CStr(), "sortie"))
						f(n->id);
				}
			}
			/// « aretes 0.3 0 712 non » : le masque tel qu'il a été demandé.
			void LireMasqueDit(const NkString &t, NkTexCalque &c) {
				NkString mot[5];
				usize k = 0;
				for (const char *p = t.CStr(); *p && k < 5; ++p)
					if (*p == ' ')
						++k;
					else
						mot[k].Append(*p);
				float32 x = -1.f;
				if (k < 4)
					return;
				c.motif = mot[0];
				(void)NkTexLireNombre(mot[1].CStr(), c.quantite);
				(void)NkTexLireNombre(mot[2].CStr(), c.echelle);
				(void)NkTexLireNombre(mot[3].CStr(), x);
				c.graine = (int32)x;
				c.inverse = Est(mot[4].CStr(), "oui");
			}
			/// Ce qu'un calque pose : son genre, l'image qui le montre, son masque.
			void Decrire(const NkNodeGraph &g, NkTexCalque &c) {
				Membres(g, c.nom, [&](NkNodeId) { ++c.noeuds; });
				bool uni = false;
				c.genre = NkTexCalqueGenre::NK_COULEUR;
				for (uint32 q = 0; q < NK_TEX_CANAUX; ++q) {
					if (c.canaux[q].noeud == NK_NODE_INVALID)
						continue;
					if (c.masque == NK_NODE_INVALID)
						c.masque = SourceDe(g, c.canaux[q].noeud, "masque").de;
					if (c.motif.Empty() && c.masque != NK_NODE_INVALID)
						LireMasqueDit(LireTexte(g, c.canaux[q].noeud, "masque_dit"), c);
					const Source s = SourceDe(g, c.canaux[q].noeud, "dessus");
					if (s.de == NK_NODE_INVALID) {
						for (uint32 k = 0; k < 3 && !uni; ++k)
							c.uni[k] = s.v[k];
						uni = true;
						continue;
					}
					const NkNode *n = g.Find(s.de);
					const bool matiere = n->label.Find("_m_", 0) != NkString::npos;
					if (c.contenu != NK_NODE_INVALID || (uni && !matiere))
						continue; // une couleur unie qui a du relief reste une couleur
					c.contenu = s.de;
					c.genre = matiere							  ? NkTexCalqueGenre::NK_MATIERE
							  : g.FindProp(s.de, NK_TP_DESSOUS)	  ? NkTexCalqueGenre::NK_REGLAGE
							  : !Est(n->type.CStr(), "image")	  ? NkTexCalqueGenre::NK_MOTIF
							  : LireTexte(g, s.de, "role").Empty() ? NkTexCalqueGenre::NK_IMAGE
																  : NkTexCalqueGenre::NK_PEINTURE;
				}
			}
			/// Remonte les cinq cartes depuis la sortie : les calques trouvés (bas vers haut) et la matière de base.
			void Lire(const NkNodeGraph &g, NkVector<NkTexCalque> &out, Source (&base)[NK_TEX_CANAUX]) {
				out.Clear();
				const NkNodeId so = LaSortie(g);
				if (so == NK_NODE_INVALID)
					return;
				NkVector<NkTexCalque> tas; // dans l'ordre où on les trouve
				NkVector<int32> chaine[NK_TEX_CANAUX];
				for (uint32 q = 0; q < NK_TEX_CANAUX; ++q) {
					NkVector<int32> haut; // du haut vers le bas
					Source s = SourceDe(g, so, kCanaux[q]);
					for (;;) {
						const NkNode *n = s.de == NK_NODE_INVALID ? nullptr : g.Find(s.de);
						const NkGraphValue *gr = n && Est(n->type.CStr(), "melange") ? g.FindProp(n->id, NK_TP_GROUPE) : nullptr;
						if (!gr)
							break;
						int32 k = NkTexTrouveCalque(tas, gr->text.CStr());
						if (k >= 0 && tas[(usize)k].canaux[q].noeud != NK_NODE_INVALID)
							break; // deux mélanges du même groupe à la suite : le second est de la matière, pas un calque
						if (k < 0) {
							k = (int32)tas.Size();
							NkTexCalque c;
							c.nom = gr->text;
							c.visible = LireOui(g, n->id, "visible");
							c.opacite = LireNombre(g, n->id, "calque");
							c.dossier = LireTexte(g, n->id, "dossier");
							c.dossierVisible = LireOui(g, n->id, "dossier_visible");
							c.dossierOpacite = LireNombre(g, n->id, "dossier_opacite");
							c.rang = (int32)LireNombre(g, n->id, "rang");
							tas.PushBack(c);
						}
						NkTexCalqueCanal &ca = tas[(usize)k].canaux[q];
						ca.noeud = n->id;
						ca.actif = LireOui(g, n->id, "canal");
						ca.opacite = LireNombre(g, n->id, "opacite");
						const int32 m = RangListe(Reglage("mode").texte, LireTexte(g, n->id, "mode").CStr());
						ca.mode = m < 0 ? 0 : m;
						haut.PushBack(k);
						s = SourceDe(g, n->id, "fond");
					}
					base[q] = s;
					for (usize i = haut.Size(); i-- > 0;)
						chaine[q].PushBack(haut[i]);
				}
				// L'ordre de la pile est celui de ses cartes ; « rang » ne départage que deux calques qui n'en partagent aucune.
				NkVector<uint8> pris;
				pris.Resize(tas.Size(), (uint8)0);
				for (usize fait = 0; fait < tas.Size(); ++fait) {
					int32 choix = -1, repli = -1;
					for (usize i = 0; i < tas.Size(); ++i) {
						if (pris[i])
							continue;
						repli = repli < 0 ? (int32)i : repli;
						bool libre = true;
						for (uint32 q = 0; q < NK_TEX_CANAUX && libre; ++q)
							for (usize k = 0; tas[i].canaux[q].noeud != NK_NODE_INVALID && k < chaine[q].Size() && chaine[q][k] != (int32)i; ++k)
								libre = libre && pris[(usize)chaine[q][k]];
						if (libre && (choix < 0 || tas[i].rang < tas[(usize)choix].rang))
							choix = (int32)i;
					}
					choix = choix < 0 ? repli : choix; // des cartes qui se contredisent (fils tirés à la main)
					pris[(usize)choix] = 1;
					out.PushBack(tas[(usize)choix]);
				}
				for (usize i = 0; i < out.Size(); ++i)
					Decrire(g, out[i]);
			}
		} // namespace

		const char *NkTexCanal(uint32 q) {
			return kCanaux[q < NK_TEX_CANAUX ? q : 0];
		}
		int32 NkTexCanalDe(const char *mot) {
			const NkString m = NkTexNormalise(mot);
			for (uint32 q = 0; q < NK_TEX_CANAUX; ++q)
				if (Est(kCanaux[q], m.CStr()))
					return (int32)q;
			return Est(m.CStr(), "relief") ? 3 : Est(m.CStr(), "color") ? 0 : -1;
		}
		const char *NkTexCalqueGenreNom(NkTexCalqueGenre g) {
			static const char *const k[] = {"couleur", "matiere", "image", "motif", "reglage", "peinture"};
			return k[(uint32)g];
		}
		const char *NkTexPileFiltres() {
			return kFiltres;
		}
		void NkTexMutationPile(int32 quoi) {
			sMutation = quoi;
		}
		void NkTexLirePile(const NkTexDocument &d, NkVector<NkTexCalque> &out) {
			Source base[NK_TEX_CANAUX];
			Lire(d.Graphe(), out, base);
		}
		int32 NkTexTrouveCalque(const NkVector<NkTexCalque> &pile, const char *nom) {
			const NkString v = NomPropre(nom);
			for (usize i = 0; i < pile.Size(); ++i)
				if (NomPropre(pile[i].nom.CStr()) == v)
					return (int32)i;
			return -1;
		}
		void NkTexPileTexte(const NkTexDocument &d, NkString &o) {
			NkVector<NkTexCalque> p;
			NkTexLirePile(d, p);
			if (p.Empty()) {
				o.Append("aucun calque : la matiere de base seule.");
				return;
			}
			auto Dit = [&](const char *a, const NkString &b = NkString(), const char *c = "") {
				o.Append(a);
				o.Append(b);
				o.Append(c);
			};
			Dit("calques, du haut vers le bas :\n");
			for (usize i = p.Size(); i-- > 0;) {
				const NkTexCalque &c = p[i];
				Dit("\"", c.nom, "\" ");
				Dit(NkTexCalqueGenreNom(c.genre));
				Dit(c.visible ? " opacite=" : " cache opacite=", NkTexEcrireNombre(c.opacite));
				for (uint32 q = 0; q < NK_TEX_CANAUX; ++q) {
					const NkTexCalqueCanal &k = c.canaux[q];
					if (k.noeud == NK_NODE_INVALID)
						continue;
					Dit(" | ", NkString(kCanaux[q]), " ");
					Dit("", k.actif ? MotListe(Reglage("mode").texte, k.mode) : NkString("coupe"), " ");
					Dit("", NkTexEcrireNombre(k.opacite));
				}
				if (c.masque != NK_NODE_INVALID && c.motif.Empty())
					Dit(" | masque ", d.Graphe().Find(c.masque)->label);
				else if (c.masque != NK_NODE_INVALID) {
					Dit(" | masque ", c.motif, c.inverse ? " inverse" : "");
					Dit(" quantite=", NkTexEcrireNombre(c.quantite));
				}
				if (!c.dossier.Empty())
					Dit(" | dossier \"", c.dossier, c.dossierVisible ? "\"" : "\" (cache)");
				Dit("\n");
			}
			Dit("(tout en bas : la matiere de base)");
		}

		// ── ÉCRIRE ───────────────────────────────────────────────────────────────
		struct NkTexPileMain {
				NkTexDocument &d;
				NkNodeGraph &g;
				NkString &rep;
				NkNodeId so = NK_NODE_INVALID;
				Source base[NK_TEX_CANAUX];
				NkVector<NkTexCalque> c;	   ///< bas vers haut
				NkVector<NkNodeId> mDe, mVers; ///< la dernière copie : un nœud, et sa copie

				NkTexPileMain(NkTexDocument &doc, NkString &r) : d(doc), g(doc.mE.g), rep(r) {
					Relire();
				}
				bool Non(const char *a, const char *b = "", const char *q = "") {
					rep.Append(a);
					rep.Append(b);
					rep.Append(q);
					return false;
				}
				template <class F>
				void Melanges(const NkTexCalque &q, F f) const {
					for (uint32 k = 0; k < NK_TEX_CANAUX; ++k)
						if (q.canaux[k].noeud != NK_NODE_INVALID)
							f(q.canaux[k].noeud);
				}
				/// Ce qu'un calque de ce rang a sous lui, sur cette carte.
				Source Dessous(uint32 q, usize rang) const {
					Source s = base[q];
					for (usize i = 0; i < rang && i < c.Size(); ++i)
						if (c[i].canaux[q].noeud != NK_NODE_INVALID)
							s = Fil(c[i].canaux[q].noeud, "sortie");
					return s;
				}
				/// Les entrées d'un nœud qui ont un fil : (nom, nœud d'où il vient, prise).
				template <class F>
				void Fils(NkNodeId id, F f) const {
					for (usize k = 0; k < g.Find(id)->sockets.Size(); ++k) {
						const NkNode *n = g.Find(id);
						const graph::NkLink *l = n->sockets[k].dir == NkSocketDir::Input ? g.IncomingOf(id, (int32)k) : nullptr;
						if (!l)
							continue;
						const NkString entree = n->sockets[k].name, prise = g.Find(l->fromNode)->sockets[(usize)l->fromSocket].name;
						f(entree, l->fromNode, prise);
					}
				}
				/// Lit la pile, et NOTE les entrées qui lisent ce qu'il y a dessous (les masques des couches d'avant).
				void Relire() {
					so = LaSortie(g);
					Lire(g, c, base);
					for (usize i = 0; i < c.Size(); ++i)
						Membres(g, c[i].nom, [&](NkNodeId id) {
							const bool melange = Est(g.Find(id)->type.CStr(), "melange");
							Fils(id, [&](const NkString &entree, NkNodeId de, const NkString &prise) {
								static const uint32 kOrdre[NK_TEX_CANAUX] = {3, 0, 1, 2, 4}; // un masque lit d'abord le relief
								for (uint32 k = 0; k < NK_TEX_CANAUX && !(melange && Est(entree.CStr(), "fond")); ++k) {
									const Source b = Dessous(kOrdre[k], i);
									if (b.de == de && b.prise == prise)
										return Noter(g, id, entree.CStr(), kOrdre[k]);
								}
							});
						});
				}
				/// Refait les fils des cinq cartes d'après la liste.
				bool Ecrire() {
					for (usize i = 0; i < c.Size(); ++i)
						Melanges(c[i], [&](NkNodeId id) {
							PoserNombre(g, id, "rang", (float32)i);
							PoserOui(g, id, "visible", c[i].visible);
							PoserNombre(g, id, "calque", c[i].opacite);
							PoserTexte(g, id, "dossier", c[i].dossier, "");
							PoserOui(g, id, "dossier_visible", c[i].dossier.Empty() || c[i].dossierVisible);
							PoserNombre(g, id, "dossier_opacite", c[i].dossier.Empty() ? 1.f : c[i].dossierOpacite);
						});
					if (sMutation == 1)
						return true;
					struct Entree {
							NkNodeId id;
							NkString nom;
							uint32 q;
							usize rang;
					};
					NkVector<Entree> suivent;
					for (usize i = 0; i < c.Size() && sMutation != 2; ++i)
						Membres(g, c[i].nom, [&](NkNodeId id) {
							for (usize k = 0; k < g.Find(id)->sockets.Size(); ++k) {
								const graph::NkSocket &s = g.Find(id)->sockets[k];
								const int32 q = s.dir == NkSocketDir::Input ? Suit(g, id, s.name.CStr()) : -1;
								if (q >= 0)
									suivent.PushBack(Entree{id, s.name, (uint32)q, i});
							}
						});
					// tout débrancher d'abord : un ordre intermédiaire ferait un cycle qui n'existe pas
					for (usize k = 0; k < suivent.Size(); ++k)
						Debrancher(g, suivent[k].id, suivent[k].nom.CStr());
					for (uint32 q = 0; q < NK_TEX_CANAUX; ++q) {
						Debrancher(g, so, kCanaux[q]);
						for (usize i = 0; i < c.Size(); ++i)
							if (c[i].canaux[q].noeud != NK_NODE_INVALID)
								Debrancher(g, c[i].canaux[q].noeud, "fond");
					}
					bool ok = true;
					for (uint32 q = 0; q < NK_TEX_CANAUX; ++q) {
						for (usize i = 0; i < c.Size(); ++i)
							if (c[i].canaux[q].noeud != NK_NODE_INVALID)
								ok = Brancher(g, c[i].canaux[q].noeud, "fond", Dessous(q, i)) && ok;
						ok = Brancher(g, so, kCanaux[q], Dessous(q, c.Size())) && ok;
					}
					for (usize k = 0; k < suivent.Size(); ++k)
						ok = Brancher(g, suivent[k].id, suivent[k].nom.CStr(), Dessous(suivent[k].q, suivent[k].rang)) && ok;
					return ok ? true : Non("ce rangement ferait une boucle : un noeud d'un calque du bas lit un calque du haut.");
				}

				// ── les noms ─────────────────────────────────────────────────────
				/// Un début de nom que personne ne porte (« rouille », puis « rouille2 »).
				NkString Libre(const char *voulu) const {
					const NkString v = NomPropre(voulu).Empty() ? NkString("calque") : NomPropre(voulu);
					for (uint32 k = 1;; ++k) {
						const NkString e = k == 1 ? v : v + NkTexEcrireNombre((float32)k), suite = e + NkString("_");
						bool pris = false;
						for (uint32 i = 0; i < g.RawNodeCount() && !pris; ++i) {
							const NkNode *n = g.RawNodeAt(i);
							pris = n && n->alive && (n->label == e || n->label.StartsWith(suite.CStr()));
						}
						if (!pris)
							return e;
					}
				}
				/// Ce titre est-il celui d'un groupe, d'un calque ou d'un dossier ?
				bool Pris(const char *titre) const {
					const NkString v = NomPropre(titre);
					bool oui = false;
					Membres(g, v, [&](NkNodeId) { oui = true; });
					for (usize i = 0; i < c.Size(); ++i)
						oui = oui || (!c[i].dossier.Empty() && NomPropre(c[i].dossier.CStr()) == v);
					return oui;
				}
				NkString TitreLibre(const NkString &voulu) const {
					const NkString v = NomPropre(voulu.CStr()).Empty() ? NkString("Calque") : voulu;
					NkString t = v;
					for (uint32 k = 2; Pris(t.CStr()); ++k)
						t = v + NkString(" ") + NkTexEcrireNombre((float32)k);
					return t;
				}
				/// Le début des noms de ses nœuds.
				NkString Racine(const NkTexCalque &q) const {
					for (uint32 k = 0; k < NK_TEX_CANAUX; ++k) {
						if (q.canaux[k].noeud == NK_NODE_INVALID)
							continue;
						const NkString l = g.Find(q.canaux[k].noeud)->label, s(kSuffixes[k]);
						const bool finit = l.Length() > s.Length() && Est(l.CStr() + (l.Length() - s.Length()), s.CStr());
						return finit ? NkString(l.CStr(), l.Length() - s.Length()) : l;
					}
					return NomPropre(q.nom.CStr());
				}
				void Grouper(NkNodeId id, const NkString &titre) {
					g.SetProp(id, NK_TP_GROUPE, graph::NkValueText(g.FindType(NK_TT_TEXTE), titre.CStr()));
				}
				/// Groupe sous `titre` tout ce qui est né depuis le nœud de rang `avant`.
				void GrouperNes(uint32 avant, const NkString &titre) {
					for (uint32 i = avant; i < g.RawNodeCount(); ++i)
						if (g.RawNodeAt(i) && g.RawNodeAt(i)->alive)
							Grouper(g.RawNodeAt(i)->id, titre);
				}
				NkNodeId Neuf(const char *type, const NkString &nom, const NkString &titre) {
					const NkNodeId id = d.AjouterNoeud(*NkTexTrouveNature(type), nom.CStr());
					Grouper(id, titre);
					return id;
				}
				/// Le mélange du calque sur cette carte ; fait s'il manque, avec le masque des autres.
				NkNodeId Canal(NkTexCalque &q, uint32 k) {
					if (q.canaux[k].noeud == NK_NODE_INVALID) {
						Source m = Gris(1.f);
						NkString dit;
						Melanges(q, [&](NkNodeId id) {
							m = SourceDe(g, id, "masque");
							dit = LireTexte(g, id, "masque_dit");
						});
						q.canaux[k].noeud = Neuf("melange", Racine(q) + NkString(kSuffixes[k]), q.nom);
						static const float32 kDepart[NK_TEX_CANAUX] = {0.5f, 0.5f, 0.f, 0.5f, 1.f};
						Brancher(g, q.canaux[k].noeud, "dessus", Gris(kDepart[k]));
						Brancher(g, q.canaux[k].noeud, "masque", m);
						PoserTexte(g, q.canaux[k].noeud, "masque_dit", dit, "");
					}
					PoserOui(g, q.canaux[k].noeud, "canal", q.canaux[k].actif = true);
					return q.canaux[k].noeud;
				}
				void Couper(NkTexCalque &q, uint32 k) {
					if (q.canaux[k].noeud != NK_NODE_INVALID)
						PoserOui(g, q.canaux[k].noeud, "canal", q.canaux[k].actif = false);
				}
				/// Retire, dans ce calque, les nœuds que plus personne ne lit (un masque remplacé).
				void Menage(const NkTexCalque &q, NkNodeId depart) {
					NkVector<NkNodeId> file;
					file.PushBack(depart);
					for (usize i = 0; i < file.Size(); ++i) {
						const NkNodeId id = file[i];
						const NkGraphValue *gr = g.Find(id) ? g.FindProp(id, NK_TP_GROUPE) : nullptr;
						bool garde = !gr || !(NomPropre(gr->text.CStr()) == NomPropre(q.nom.CStr()));
						for (uint32 k = 0; k < g.LinkCount() && !garde; ++k)
							garde = g.LinkAt(k) && g.LinkAt(k)->fromNode == id;
						if (garde)
							continue;
						Fils(id, [&](const NkString &, NkNodeId de, const NkString &) { file.PushBack(de); });
						g.RemoveNode(id);
					}
				}
				bool Jouer(const NkString &lignes) {
					NkString e;
					++d.mLot; // un lot factice, comme « modele » : un seul cran, celui d'Executer
					const uint32 refus = d.ExecuterTexte(lignes.CStr(), e);
					--d.mLot;
					return refus ? Non("calque impossible : ", e.CStr()) : true;
				}

				// ── les masques ──────────────────────────────────────────────────
				bool Masquer(usize i, const char *motifBrut, float32 quantite, float32 echelle, int32 graine, bool inverse) {
					NkTexCalque &q = c[i];
					const NkString motif = NkTexNormalise(motifBrut);
					auto Texte = [&](const Source &s) { return s.de == NK_NODE_INVALID ? NkString() : g.Find(s.de)->label + NkString(".") + s.prise; };
					const bool aucun = motif.Empty() || Est(motif.CStr(), "aucun") || Est(motif.CStr(), "non") || Est(motif.CStr(), "tout");
					const Source h = Dessous(3, i), o = Dessous(4, i);
					if (graine < 0) // changer sa quantité ne change pas ses taches
						graine = q.motif == motif && q.graine >= 0 ? q.graine : 700 + 13 * (int32)g.NodeCount();
					const bool litOcclusion = Est(motif.CStr(), "occlusion") && o.de != NK_NODE_INVALID;
					NkString lignes, valeur;
					const NkString nom = Libre((Racine(q) + NkString("_mq")).CStr());
					if (!aucun && !NkTexMasqueTexte(d, nom.CStr(), motif.CStr(), quantite, echelle, graine, Texte(h).CStr(), Texte(o).CStr(), lignes, valeur, rep))
						return false;
					if (!valeur.Empty() && inverse) {
						lignes = lignes + NkString("ajouter inverser ") + nom + NkString("_inverse\nrelier ") + valeur + NkString(" -> ") + nom + NkString("_inverse.entree\n");
						valeur = nom + NkString("_inverse.sortie");
					}
					NkNodeId vieux = NK_NODE_INVALID;
					Melanges(q, [&](NkNodeId id) {
						vieux = vieux == NK_NODE_INVALID ? SourceDe(g, id, "masque").de : vieux;
						Debrancher(g, id, "masque");
					});
					const uint32 avant = g.RawNodeCount();
					if (!Jouer(lignes))
						return false;
					GrouperNes(avant, q.nom);
					for (uint32 k = avant; k < g.RawNodeCount(); ++k) // ce qu'il lit dessous le suivra
						if (g.RawNodeAt(k) && g.RawNodeAt(k)->alive) {
							const NkNodeId id = g.RawNodeAt(k)->id;
							Fils(id, [&](const NkString &entree, NkNodeId de, const NkString &) {
								if (de == h.de || de == o.de)
									Noter(g, id, entree.CStr(), litOcclusion ? 4u : 3u);
							});
						}
					Source s = Gris(1.f);
					if (!valeur.Empty()) {
						NkString tete, prise;
						bool pt = false;
						for (const char *p = valeur.CStr(); *p; ++p)
							if (*p == '.')
								pt = true;
							else
								(pt ? prise : tete).Append(*p);
						const NkNodeId de = d.Trouve(tete.CStr());
						s = Fil(de, pt ? prise.CStr() : NkTexTrouveNature(g.Find(de)->type.CStr())->sorties[0].nom);
					}
					const NkString dit = valeur.Empty() ? NkString() : motif + NkString(" ") + NkTexEcrireNombre(quantite) + NkString(" ") + NkTexEcrireNombre(echelle) + NkString(" ") + NkTexEcrireNombre((float32)graine) + NkString(inverse ? " oui" : " non");
					Melanges(q, [&](NkNodeId id) {
						Brancher(g, id, "masque", s);
						PoserTexte(g, id, "masque_dit", dit, "");
					});
					if (vieux != NK_NODE_INVALID)
						Menage(q, vieux);
					return true;
				}

				// ── les réglages d'un calque ─────────────────────────────────────
				bool Nombre(const char *cle, const NkString &v, float32 mini, float32 maxi, float32 &x) {
					float32 lu = 0.f;
					if (NkTexLireNombre(v.CStr(), lu) && lu >= mini && lu <= maxi) {
						x = lu;
						return true;
					}
					Non(cle, " attend un nombre de ", NkTexEcrireNombre(mini).CStr());
					Non(" a ", NkTexEcrireNombre(maxi).CStr());
					return Non(" (recu « ", v.CStr(), " »).");
				}
				bool Oui(const char *cle, const NkString &v, bool &x) {
					const NkString m = NkTexNormalise(v.CStr());
					const int32 r = RangListe("oui|1|true|non|0|false", m.CStr());
					if (r >= 0) {
						x = r < 3;
						return true;
					}
					Non(cle, " attend oui ou non");
					return Non(" (recu « ", v.CStr(), " »).");
				}
				/// « couleur,relief » ; faux : un mot n'est pas une carte.
				bool Cartes(const NkString &v, bool (&voulus)[NK_TEX_CANAUX]) {
					NkString un;
					for (bool &q : voulus)
						q = false;
					const NkString l = NkTexNormalise(v.CStr());
					for (const char *p = l.CStr();; ++p) {
						if ((*p >= 'a' && *p <= 'z') || *p == '_') {
							un.Append(*p);
							continue;
						}
						const int32 e = NkTexCanalDe(un.CStr());
						if (e < 0 && !un.Empty())
							return Non("carte inconnue « ", un.CStr(), " ». Permis : couleur, rugosite, metal, hauteur, occlusion.");
						if (e >= 0)
							voulus[e] = true;
						un = NkString();
						if (!*p)
							return true;
					}
				}
				bool Regler(usize i, const NkString &cleBrute, const NkString &v) {
					NkTexCalque &q = c[i];
					NkString cle, suite;
					bool pt = false;
					const NkString n = NkTexNormalise(cleBrute.CStr());
					for (const char *p = n.CStr(); *p; ++p)
						if (*p == '.' && !pt)
							pt = true;
						else
							(pt ? suite : cle).Append(*p);
					const int32 k = pt ? NkTexCanalDe(suite.CStr()) : -1;
					if (pt && k < 0)
						return Non("carte inconnue « ", suite.CStr(), " ». Permis : couleur, rugosite, metal, hauteur, occlusion.");
					float32 x = 0.f;
					bool oui = false;
					auto Touche = [&]() {
						if (k < 0 || q.canaux[k].noeud != NK_NODE_INVALID)
							return true;
						return Non("ce calque ne touche pas cette carte : d'abord « canal.", kCanaux[k], "=oui ».");
					};
					if (Est(cle.CStr(), "visible") && !pt)
						return Oui("visible", v, q.visible);
					if (Est(cle.CStr(), "opacite")) {
						if (!Nombre("opacite", v, 0.f, 1.f, x) || !Touche())
							return false;
						if (k < 0)
							q.opacite = x;
						else
							PoserNombre(g, q.canaux[k].noeud, "opacite", q.canaux[k].opacite = x);
						return true;
					}
					if (Est(cle.CStr(), "mode")) {
						const NkString m = NkTexNormalise(v.CStr());
						if (RangListe(Reglage("mode").texte, m.CStr()) < 0)
							return Non("mode inconnu. Permis : ", Reglage("mode").texte, ".");
						if (!Touche())
							return false;
						const bool tous = k < 0 && q.canaux[0].noeud == NK_NODE_INVALID; // sans carte nommée : celle qu'on voit, la couleur
						for (uint32 e = 0; e < NK_TEX_CANAUX; ++e)
							if (q.canaux[e].noeud != NK_NODE_INVALID && (tous || (int32)e == (k < 0 ? 0 : k)))
								PoserTexte(g, q.canaux[e].noeud, "mode", m, "normal");
						return true;
					}
					if (Est(cle.CStr(), "canal") && k >= 0) {
						if (!Oui("canal", v, oui))
							return false;
						if (oui)
							Canal(q, (uint32)k);
						else
							Couper(q, (uint32)k);
						return true;
					}
					if (Est(cle.CStr(), "canaux")) {
						bool voulus[NK_TEX_CANAUX];
						if (!Cartes(v, voulus))
							return false;
						for (uint32 e = 0; e < NK_TEX_CANAUX; ++e)
							if (voulus[e])
								Canal(q, e);
							else
								Couper(q, e);
						return true;
					}
					if (Est(cle.CStr(), "relief") && !pt) { // une épaisseur : le calque monte (ou creuse) là où il est posé
						if (!Nombre("relief", v, -1.f, 1.f, x))
							return false;
						const bool neuf = q.canaux[3].noeud == NK_NODE_INVALID;
						const NkNodeId id = Canal(q, 3);
						if (neuf)
							Brancher(g, id, "dessus", Gris(1.f));
						PoserTexte(g, id, "mode", NkString(x < 0.f ? "soustraire" : "ajouter"), "normal");
						PoserNombre(g, id, "opacite", q.canaux[3].opacite = x < 0.f ? -x : x);
						return true;
					}
					const int32 carte = pt ? -1 : NkTexCanalDe(cle.CStr());
					if (carte == 0) {
						Source u;
						u.n = 3;
						if (!NkTexLireCouleur(v.CStr(), u.v))
							return Non("couleur attend #rrggbb ou un nom de couleur (recu « ", v.CStr(), " »).");
						const NkNodeId id = Canal(q, 0);
						const Source s = SourceDe(g, id, "dessus");
						if (s.de == NK_NODE_INVALID)
							return Brancher(g, id, "dessus", u);
						const NkString type = g.Find(s.de)->type; // une rampe, une couleur unie : elle prend la couleur et garde ses nuances
						if (Est(type.CStr(), "rampe") || Est(type.CStr(), "uniforme"))
							return d.PoserReglage(s.de, "couleur", v.CStr(), rep);
						return Non("ce calque tient sa couleur du noeud « ", g.Find(s.de)->label.CStr(), " » : poser par-dessus un calque « reglage » (filtre=teinte), ou regler ce noeud.");
					}
					if (carte > 0) {
						if (!Nombre(kCanaux[carte], v, 0.f, 1.f, x))
							return false;
						const NkNodeId id = Canal(q, (uint32)carte), vieux = SourceDe(g, id, "dessus").de;
						Brancher(g, id, "dessus", Gris(x));
						if (vieux != NK_NODE_INVALID)
							Menage(q, vieux);
						return true;
					}
					// le reste est un réglage de ce qu'il pose : « saturation=0.5 » sur un calque de teinte
					bool trouve = false;
					for (uint32 e = 0; e < NK_TEX_CANAUX && !pt; ++e) {
						const Source s = q.canaux[e].noeud == NK_NODE_INVALID ? Source() : SourceDe(g, q.canaux[e].noeud, "dessus");
						if (s.de == NK_NODE_INVALID || NkTexTrouveNature(g.Find(s.de)->type.CStr())->TrouveReglage(cle.CStr()) < 0)
							continue;
						trouve = true;
						if (!d.PoserReglage(s.de, cle.CStr(), v.CStr(), rep))
							return false;
					}
					return trouve ? true : Non("un calque n'a pas de reglage « ", cleBrute.CStr(), " ». Permis : opacite, visible, mode, canal.<carte>, canaux, couleur, rugosite, metal, relief, occlusion.");
				}

				// ── ranger ───────────────────────────────────────────────────────
				/// Les rangs que ce nom désigne : un calque, ou tous ceux d'un dossier.
				bool Viser(const char *nom, NkVector<usize> &out, bool *dossier = nullptr) {
					const int32 k = NkTexTrouveCalque(c, nom);
					if (dossier)
						*dossier = k < 0;
					if (k >= 0)
						out.PushBack((usize)k);
					for (usize i = 0; i < c.Size() && k < 0; ++i)
						if (!c[i].dossier.Empty() && NomPropre(c[i].dossier.CStr()) == NomPropre(nom))
							out.PushBack(i);
					if (!out.Empty())
						return true;
					Non("aucun calque ni dossier « ", nom, " ».");
					for (usize i = 0; i < c.Size(); ++i)
						Non(i ? ", " : " Calques : ", c[i].nom.CStr());
					return Non(c.Empty() ? " La pile est vide : « pile ajouter couleur \"Nom\" couleur=#rrggbb »." : ".");
				}
				/// Les rangs `qui` passent juste au-dessus du rang `ou` (-1 : tout en bas).
				void Deplacer(const NkVector<usize> &qui, int32 ou) {
					NkVector<NkTexCalque> n;
					auto Poser = [&]() {
						for (usize k = 0; k < qui.Size(); ++k)
							n.PushBack(c[qui[k]]);
					};
					if (ou < 0)
						Poser();
					for (usize i = 0; i < c.Size(); ++i) {
						bool part = false;
						for (usize k = 0; k < qui.Size(); ++k)
							part = part || qui[k] == i;
						if (!part)
							n.PushBack(c[i]);
						if ((int32)i == ou)
							Poser();
					}
					c = n;
				}
				void Adopter(NkTexCalque &q, const NkTexCalque *de) {
					q.dossier = de ? de->dossier : NkString();
					q.dossierVisible = de ? de->dossierVisible : true;
					q.dossierOpacite = de ? de->dossierOpacite : 1.f;
				}
				/// Le rang le plus haut (ou le plus bas) du dossier du calque `i` ; lui-même s'il n'en a pas.
				int32 Bout(usize i, bool haut) const {
					const int32 pas = haut ? 1 : -1;
					int32 k = (int32)i;
					while (!c[i].dossier.Empty() && k + pas >= 0 && k + pas < (int32)c.Size() && c[(usize)(k + pas)].dossier == c[i].dossier)
						k += pas;
					return k;
				}
				bool Ranger(const char *verbe, const char *nom, const char *autre) {
					NkVector<usize> qui, la;
					bool dossier = false, versDossier = false;
					if (!Viser(nom, qui, &dossier))
						return false;
					const bool sur = Est(verbe, "sur");
					if (sur || Est(verbe, "sous")) {
						if (!Viser(autre, la, &versDossier))
							return false;
						usize cible = sur ? la[la.Size() - 1] : la[0];
						if (dossier && !versDossier) // un dossier ne se range pas DANS un autre : au-dessus, ou au-dessous
							cible = (usize)Bout(cible, sur);
						for (usize k = 0; k < qui.Size(); ++k)
							if (qui[k] == cible && !(versDossier && !dossier))
								return Non("un calque ne se range pas par rapport a lui-meme.");
						if (!dossier)
							Adopter(c[qui[0]], versDossier ? nullptr : &c[cible]);
						Deplacer(qui, sur ? (int32)cible : (int32)cible - 1);
						return true;
					}
					const bool haut = Est(verbe, "monter");
					const int32 v = haut ? (int32)qui[qui.Size() - 1] + 1 : (int32)qui[0] - 1;
					const bool dedans = v >= 0 && v < (int32)c.Size();
					NkTexCalque &q = c[qui[0]];
					if (!dossier && !q.dossier.Empty() && (!dedans || !(c[(usize)v].dossier == q.dossier))) {
						Adopter(q, nullptr); // au bord de son dossier : il en sort, à la même place
						return true;
					}
					if (!dedans)
						return Non(haut ? "il est deja tout en haut." : "il est deja tout en bas (au-dessus de la matiere de base).");
					if (!dossier && q.dossier.Empty() && !c[(usize)v].dossier.Empty()) {
						Adopter(q, &c[(usize)v]); // il entre dans le dossier voisin
						return true;
					}
					const int32 saut = dossier ? Bout((usize)v, haut) : v;
					Deplacer(qui, haut ? saut : saut - 1);
					return true;
				}
				bool Classer(const char *nom, const char *dossier) {
					NkVector<usize> qui;
					bool estDossier = false;
					if (!Viser(nom, qui, &estDossier))
						return false;
					if (estDossier)
						return Non("« ", nom, " » est deja un dossier : un dossier ne va pas dans un dossier.");
					const usize i = qui[0];
					if (!dossier[0] || Est(NkTexNormalise(dossier).CStr(), "aucun")) {
						const int32 haut = Bout(i, true);
						Adopter(c[i], nullptr);
						Deplacer(qui, haut);
						return true;
					}
					int32 dernier = -1;
					for (usize k = 0; k < c.Size(); ++k)
						if (k != i && !c[k].dossier.Empty() && NomPropre(c[k].dossier.CStr()) == NomPropre(dossier))
							dernier = (int32)k;
					if (dernier >= 0) {
						Adopter(c[i], &c[(usize)dernier]);
						Deplacer(qui, dernier);
						return true;
					}
					if (Pris(dossier)) // un dossier neuf : il lui faut un nom à lui
						return Non("« ", dossier, " » est deja le nom d'un calque ou d'un groupe : choisir un autre nom de dossier.");
					const int32 haut = Bout(i, true);
					Adopter(c[i], nullptr);
					c[i].dossier = NkString(dossier);
					Deplacer(qui, haut);
					return true;
				}

				// ── ajouter, dupliquer, retirer ──────────────────────────────────
				NkNodeId Copie(NkNodeId id) const {
					for (usize i = 0; i < mDe.Size(); ++i)
						if (mDe[i] == id)
							return mVers[i];
					return NK_NODE_INVALID;
				}
				/// Copie les nœuds choisis et les fils entre eux. `s` peut être notre propre graphe : rien n'y est tenu par adresse.
				template <class C, class N>
				void Copier(const NkNodeGraph &s, const NkString &titre, C choisi, N nomme) {
					mDe.Clear();
					mVers.Clear();
					const uint32 combien = s.RawNodeCount();
					for (uint32 i = 0; i < combien; ++i) {
						if (!s.RawNodeAt(i) || !s.RawNodeAt(i)->alive || !choisi(*s.RawNodeAt(i)))
							continue;
						const NkNode vieux = *s.RawNodeAt(i);
						const NkNodeId id = Neuf(vieux.type.CStr(), nomme(vieux), titre);
						for (usize k = 0; k < vieux.props.Size(); ++k)
							if (!Est(vieux.props[k].name.CStr(), NK_TP_GROUPE))
								g.SetProp(id, vieux.props[k].name.CStr(), vieux.props[k].value);
						if (const NkGraphValue *p = g.FindProp(id, NK_TP_PRISES)) // les prises ouvertes sur ses reglages : sans elles, il en manque
							d.PoserPrises(id, NkString(p->text).CStr());
						for (usize k = 0; k < vieux.sockets.Size(); ++k)
							g.Find(id)->sockets[k].defaultValue = vieux.sockets[k].defaultValue;
						mDe.PushBack(vieux.id);
						mVers.PushBack(id);
					}
					for (usize i = 0; i < mDe.Size(); ++i)
						for (usize k = 0; k < s.Find(mDe[i])->sockets.Size(); ++k) {
							const NkNode *n = s.Find(mDe[i]);
							const graph::NkLink *l = n->sockets[k].dir == NkSocketDir::Input ? s.IncomingOf(n->id, (int32)k) : nullptr;
							if (!l)
								continue;
							const NkNodeId lui = Copie(l->fromNode), de = lui == NK_NODE_INVALID && &s == &g ? l->fromNode : lui;
							const NkString prise = s.Find(l->fromNode)->sockets[(usize)l->fromSocket].name, entree = n->sockets[k].name;
							if (de != NK_NODE_INVALID)
								g.Connect(de, prise.CStr(), mVers[i], entree.CStr());
						}
				}
				/// Une matière de la bibliothèque, entière : la même image qu'elle, seule.
				bool PoserMatiere(NkTexCalque &q, const char *cle, const NkString &racine) {
					NkTexDocument md;
					NkString r;
					if (!md.Executer((NkString("modele ") + NkString(cle)).CStr(), r))
						return Non(r.CStr());
					const NkNodeGraph &s = md.Graphe();
					const NkNodeId fin = LaSortie(s);
					Copier(s, q.nom, [&](const NkNode &n) { return n.id != fin; }, [&](const NkNode &n) { return racine + NkString("_m_") + n.label; });
					for (uint32 k = 0; k < NK_TEX_CANAUX; ++k) {
						Source u = SourceDe(s, fin, kCanaux[k]);
						const NkGraphValue *v = s.SocketDefault(fin, kCanaux[k], NkSocketDir::Input);
						if (u.de == NK_NODE_INVALID && !(v && v->IsSet()) && k == 4)
							continue; // elle ne dit rien de l'occlusion : celle du dessous reste
						q.canaux[k].noeud = Neuf("melange", racine + NkString(kSuffixes[k]), q.nom);
						u.de = u.de != NK_NODE_INVALID ? Copie(u.de) : u.de;
						Brancher(g, q.canaux[k].noeud, "dessus", u);
					}
					return true;
				}
				bool Dupliquer(const char *nom, NkString &titre) {
					NkVector<usize> qui, neuf;
					bool dossier = false;
					if (!Viser(nom, qui, &dossier))
						return false;
					if (dossier)
						return Non("un dossier ne se duplique pas : dupliquer ses calques un par un.");
					NkTexCalque q = c[qui[0]];
					titre = TitreLibre(titre.Empty() ? q.nom + NkString(" copie") : titre);
					const NkString racine = Racine(q), neuve = Libre(titre.CStr()), lui = NomPropre(q.nom.CStr());
					Copier(g, titre, [&](const NkNode &n) {
							const NkGraphValue *gr = g.FindProp(n.id, NK_TP_GROUPE);
							return gr && NomPropre(gr->text.CStr()) == lui && !Est(n.type.CStr(), "sortie"); },
						   [&](const NkNode &n) { return neuve + (n.label.StartsWith(racine.CStr()) ? NkString(n.label.CStr() + racine.Length()) : NkString("_") + n.label); });
					q.nom = titre;
					for (NkTexCalqueCanal &k : q.canaux)
						k.noeud = k.noeud != NK_NODE_INVALID ? Copie(k.noeud) : k.noeud;
					c.PushBack(q);
					neuf.PushBack(c.Size() - 1);
					Deplacer(neuf, (int32)qui[0]);
					return true;
				}
				bool Retirer(const char *nom) {
					NkVector<usize> qui;
					if (!Viser(nom, qui))
						return false;
					NkVector<NkTexCalque> reste;
					NkVector<NkNodeId> morts;
					for (usize i = 0; i < c.Size(); ++i) {
						bool part = false;
						for (usize k = 0; k < qui.Size(); ++k)
							part = part || qui[k] == i;
						if (part)
							Membres(g, c[i].nom, [&](NkNodeId id) { morts.PushBack(id); });
						else
							reste.PushBack(c[i]);
					}
					c = reste;
					if (!Ecrire())
						return false;
					for (usize i = 0; i < morts.Size(); ++i)
						g.RemoveNode(morts[i]);
					return true;
				}
				bool Ajouter(const NkString &genreBrut, NkString &titre, const NkVector<NkString> &cle, const NkVector<NkString> &val) {
					enum { MATIERE, FICHIER, MOTIF, FILTRE, MASQUE, SUR, DOSSIER, SOUS, DITS };
					NkString dit[DITS]; // ce qui fait le calque ; le reste se règle ensuite
					const int32 genre = RangListe("couleur|matiere|image|motif|reglage|peinture", NkTexNormalise(genreBrut.CStr()).CStr());
					if (genre < 0)
						return Non("genre de calque inconnu « ", genreBrut.CStr(), " ». Permis : couleur, matiere, image, motif, reglage.");
					float32 quantite = 0.3f, echelle = 0.f, graine = -1.f;
					bool inverse = false, cartes[NK_TEX_CANAUX] = {true};
					NkVector<NkString> k2, v2;
					NkString couche;
					for (usize i = 0; i < cle.Size(); ++i) {
						const NkString k = NkTexNormalise(cle[i].CStr());
						const int32 q = RangListe("matiere|fichier|motif|filtre|masque|sur|dossier|sous", k.CStr());
						bool ok = true;
						if (q >= 0)
							dit[q] = val[i];
						else if (Est(k.CStr(), "quantite"))
							ok = Nombre("quantite", val[i], 0.01f, 1.f, quantite);
						else if (Est(k.CStr(), "echelle"))
							ok = Nombre("echelle", val[i], 1.f, 256.f, echelle);
						else if (Est(k.CStr(), "graine"))
							ok = Nombre("graine", val[i], 0.f, 99999.f, graine);
						else if (Est(k.CStr(), "inverse"))
							ok = Oui("inverse", val[i], inverse);
						else if (genre == 3 && RangListe("couleur|rugosite|metal|relief", k.CStr()) >= 0)
							couche = couche + NkString(" ") + k + NkString("=") + val[i];
						else if (genre == 4 && Est(k.CStr(), "canaux"))
							ok = Cartes(val[i], cartes);
						else {
							k2.PushBack(cle[i]);
							v2.PushBack(val[i]);
						}
						if (!ok)
							return false;
					}
					const NkTexModele *modele = genre == 1 ? NkTexTrouveModele(dit[MATIERE].CStr()) : nullptr;
					static const char *const kTitres[] = {"Couleur", "Matière", "Image", "Motif", "Réglage", "Peinture"};
					titre = TitreLibre(!titre.Empty() ? titre : NkString(modele ? modele->titre : kTitres[genre]));
					NkTexCalque q;
					q.nom = titre;
					const NkString racine = Libre(titre.CStr());
					if (genre == 1) {
						if (!modele) {
							Non(dit[MATIERE].Empty() ? "quelle matiere ? « matiere=<un modele> »" : "pas de matiere « ", dit[MATIERE].CStr(), dit[MATIERE].Empty() ? "" : " » dans les modeles");
							for (uint32 i = 0; i < NkTexModeleCount(); ++i)
								Non(i ? ", " : ". Permis : ", NkTexModeleAt(i).cle);
							return Non(".");
						}
						if (!PoserMatiere(q, modele->cle, racine))
							return false;
					} else if (genre == 2 || genre == 5) {
						if (dit[FICHIER].Empty())
							return Non("quelle image ? « fichier=\"C:/dossier/image.png\" ».");
						const NkNodeId im = Neuf("image", racine + NkString("_image"), titre);
						if (!d.PoserReglage(im, "fichier", dit[FICHIER].CStr(), rep))
							return false;
						PoserTexte(g, im, "role", NkString(genre == 5 ? "peinture" : ""), "");
						q.canaux[0].noeud = Neuf("melange", racine, titre);
						Brancher(g, q.canaux[0].noeud, "dessus", Fil(im, "couleur"));
					} else if (genre == 3) { // le motif, sa quantité et ses nuances : la couche de l'assistant, telle quelle
						NkString l = NkString("couche ") + racine + NkString(" motif=") + (dit[MOTIF].Empty() ? NkString("taches") : dit[MOTIF]) + NkString(" quantite=") + NkTexEcrireNombre(quantite);
						l = l + (echelle > 0.f ? NkString(" echelle=") + NkTexEcrireNombre(echelle) : NkString()) + (graine >= 0.f ? NkString(" graine=") + NkTexEcrireNombre(graine) : NkString());
						l = l + (couche.Empty() ? NkString(" couleur=#808080") : couche);
						const uint32 avant = g.RawNodeCount();
						const NkVector<NkTexCalque> dessous = c; // la couche se pose tout en haut : le reste de la pile n'a pas bougé
						if (!Jouer(l))
							return false;
						GrouperNes(avant, titre);
						Relire();
						const int32 lui = NkTexTrouveCalque(c, titre.CStr());
						if (lui < 0 || c.Size() != dessous.Size() + 1)
							return Non("ce motif ne fait pas un calque.");
						q = c[(usize)lui];
						c = dessous;
					} else if (genre == 4) {
						const NkTexNature *nat = NkTexTrouveNature(dit[FILTRE].Empty() ? "teinte" : dit[FILTRE].CStr());
						if (!nat || RangListe(kFiltres, nat->cle) < 0)
							return Non("reglage inconnu « ", dit[FILTRE].CStr(), " ». Permis : teinte, niveaux, flou, inverser, seuil, rampe, mosaique, transformer.");
						for (uint32 e = 0; e < NK_TEX_CANAUX; ++e) {
							if (!cartes[e])
								continue;
							const NkNodeId n = Neuf(nat->cle, racine + NkString("_filtre") + NkString(kSuffixes[e]), titre);
							Noter(g, n, nat->entrees[0].nom, e);
							q.canaux[e].noeud = Neuf("melange", racine + NkString(kSuffixes[e]), titre);
							Brancher(g, q.canaux[e].noeud, "dessus", Fil(n, nat->sorties[0].nom));
						}
					} else {
						q.canaux[0].noeud = Neuf("melange", racine, titre);
						Brancher(g, q.canaux[0].noeud, "dessus", Gris(0.5f));
					}
					c.PushBack(q);
					for (usize k = 0; k < k2.Size(); ++k)
						if (!Regler(c.Size() - 1, k2[k], v2[k]))
							return false;
					if (!dit[DOSSIER].Empty() && !Classer(titre.CStr(), dit[DOSSIER].CStr()))
						return false;
					if ((!dit[SUR].Empty() && !Ranger("sur", titre.CStr(), dit[SUR].CStr())) || (!dit[SOUS].Empty() && !Ranger("sous", titre.CStr(), dit[SOUS].CStr())))
						return false;
					if (dit[MASQUE].Empty())
						return true;
					// il est dans la pile, à sa place : son masque peut lire ce qu'il y a dessous
					return Ecrire() && Masquer((usize)NkTexTrouveCalque(c, titre.CStr()), dit[MASQUE].CStr(), quantite, echelle, (int32)graine, inverse);
				}
				bool ReglerDossier(const NkVector<usize> &qui, const NkString &cle, const NkString &v) {
					const int32 k = RangListe("opacite|visible", NkTexNormalise(cle.CStr()).CStr());
					float32 x = 1.f;
					bool oui = true;
					if (k < 0)
						return Non("un dossier se regle par opacite et visible ; le reste appartient a ses calques.");
					if (k ? !Oui("visible", v, oui) : !Nombre("opacite", v, 0.f, 1.f, x))
						return false;
					for (usize q = 0; q < qui.Size(); ++q)
						if (k)
							c[qui[q]].dossierVisible = oui;
						else
							c[qui[q]].dossierOpacite = x;
					return true;
				}
				bool Renommer(const NkVector<usize> &qui, bool dossier, const char *vieux, const char *neuf) {
					const bool lui = NomPropre(vieux) == NomPropre(neuf); // seulement ses majuscules ou ses accents
					if (NomPropre(neuf).Empty() || (!lui && Pris(neuf)))
						return Non("« ", neuf, " » ne convient pas : nom vide, ou deja pris.");
					NkVector<NkNodeId> siens;
					for (usize k = 0; k < qui.Size(); ++k)
						if (dossier)
							c[qui[k]].dossier = NkString(neuf);
						else
							Membres(g, c[qui[k]].nom, [&](NkNodeId id) { siens.PushBack(id); });
					for (usize k = 0; k < siens.Size(); ++k)
						Grouper(siens[k], NkString(neuf));
					if (!dossier)
						c[qui[0]].nom = NkString(neuf);
					return true;
				}
		};

		bool NkTexDocument::Empiler(const NkVector<NkString> &nu, const NkVector<NkString> &cle, const NkVector<NkString> &valeur, NkString &rep, bool &change) {
			const NkString quoi = nu.Size() ? NkTexNormalise(nu[0].CStr()) : NkString("lire");
			const char *a = nu.Size() > 1 ? nu[1].CStr() : "", *b = nu.Size() > 2 ? nu[2].CStr() : "";
			enum { LIRE, AJOUTER, REGLER, MASQUE, SUR, SOUS, MONTER, DESCENDRE, DOSSIER, DUPLIQUER, RENOMMER, RETIRER, SUPPRIMER };
			const int32 v = RangListe("lire|ajouter|regler|masque|sur|sous|monter|descendre|dossier|dupliquer|renommer|retirer|supprimer", quoi.CStr());
			if (v == LIRE) {
				NkTexPileTexte(*this, rep);
				return true;
			}
			NkTexPileMain m(*this, rep);
			if (v < 0)
				return m.Non("« pile ", quoi.CStr(), " » n'existe pas. Permis : lire, ajouter, regler, masque, sur, sous, monter, descendre, dossier, dupliquer, renommer, retirer.");
			if (!a[0])
				return m.Non(v == AJOUTER ? "forme attendue : pile ajouter couleur|matiere|image|motif|reglage \"Nom\" [reglage=valeur...]" : "forme attendue : pile <verbe> \"Nom du calque\" ...");
			NkString nom(a);
			const char *fait = "range";
			bool ok = true;
			if (v == AJOUTER) {
				nom = NkString(b);
				fait = "calque pose";
				ok = m.Ajouter(nu[1], nom, cle, valeur);
			} else if (v == DUPLIQUER) {
				nom = NkString(b);
				fait = "copie";
				ok = m.Dupliquer(a, nom);
			} else if (v == RETIRER || v == SUPPRIMER) {
				fait = "calque retire";
				ok = m.Retirer(a);
			} else if (v == DOSSIER)
				ok = m.Classer(a, b);
			else if (v >= SUR && v <= DESCENDRE)
				ok = m.Ranger(quoi.CStr(), a, b);
			else {
				NkVector<usize> qui;
				bool dossier = false;
				if (!m.Viser(a, qui, &dossier))
					return false;
				if (v == RENOMMER) {
					nom = NkString(b);
					fait = "renomme";
					ok = m.Renommer(qui, dossier, a, b);
				} else if (v == REGLER) {
					fait = "regle";
					if (!cle.Size())
						return m.Non("forme attendue : pile regler \"Nom\" opacite=0.5 visible=non mode=multiplier ...");
					for (usize i = 0; i < cle.Size() && ok; ++i)
						ok = dossier ? m.ReglerDossier(qui, cle[i], valeur[i]) : m.Regler(qui[0], cle[i], valeur[i]);
				} else { // MASQUE
					bool inverse = false;
					float32 quantite = 0.3f, echelle = 0.f, graine = -1.f;
					fait = "masque de";
					if (dossier || !b[0])
						return m.Non(dossier ? "un dossier n'a pas de masque : masquer ses calques." : "forme attendue : pile masque \"Nom\" aretes|creux|relief|occlusion|taches|...|aucun [quantite= echelle= inverse=oui]");
					for (usize i = 0; i < cle.Size() && ok; ++i) {
						const int32 k = RangListe("quantite|echelle|graine|inverse", NkTexNormalise(cle[i].CStr()).CStr());
						ok = k == 0	  ? m.Nombre("quantite", valeur[i], 0.01f, 1.f, quantite)
							 : k == 1 ? m.Nombre("echelle", valeur[i], 1.f, 256.f, echelle)
							 : k == 2 ? m.Nombre("graine", valeur[i], 0.f, 99999.f, graine)
							 : k == 3 ? m.Oui("inverse", valeur[i], inverse)
									  : m.Non("un masque se regle par quantite, echelle, graine et inverse (recu « ", cle[i].CStr(), " »).");
					}
					ok = ok && m.Masquer(qui[0], b, quantite, echelle, (int32)graine, inverse);
				}
			}
			if (!ok || (v < RETIRER && !m.Ecrire())) // retirer a déjà refait les fils
				return false;
			RangerNeufs();
			rep = NkString(fait) + NkString(" « ") + nom + NkString(" »");
			return change = true;
		}

	} // namespace textures
} // namespace nkentseu
