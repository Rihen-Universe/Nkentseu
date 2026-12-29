// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexOverlay.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// LA COUCHE (15/12/2026) : « ajoute de la rouille », « couverte de mousse », « un mur de
// briques ». Une phrase pour une personne, huit noeuds et douze liens dans le graphe : un
// petit modele s'y perd, et une personne aussi. Le verbe « couche » ecrit ces noeuds EN
// COMMANDES ORDINAIRES (NkTexDocument::Execute), groupes sous le nom de la couche : tout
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
			/// La repartition des gris d'un motif : elle donne le seuil d'une quantite. Les huit dernieres sont
			/// retenues, sur tous les fils : l'editeur fait mesurer un masque d'avance, hors du fil de l'ecran, puis
			/// joue la commande.
			constexpr int32 kCells = 2048;

			struct Distribution {
					uint64 key = 0;
					int32 n = 0;
					uint32 h[kCells] = {};
			};

			struct KeptSet {
					threading::NkMutex lock;
					Distribution r[8];
					uint32 measures = 0;
			};

			KeptSet &GetKeptSet() {
				static KeptSet s;
				return s;
			}

			/// La somme des lignes, pas leur suite : un document relu range ses noeuds autrement, et reste le meme.
			uint64 Fingerprint(const NkString &text, const NkString &node) {
				const uint64 kStart = 1469598103934665603ull;
				uint64 sum = 0, x = kStart;
				const NkString *const kTwo[] = {&text, &node};
				for (const NkString *s : kTwo) {
					for (usize i = 0; i < s->Size(); ++i) {
						if ((*s)[i] == '\n') {
							sum += x ^ (x >> 29);
							x = kStart;
						} else
							x = (x ^ (uint8)(*s)[i]) * 1099511628211ull;
					}
				}
				sum += (x ^ (x >> 31)) * 3u;
				return sum ? sum : 1u;
			}

			bool Equals(const char *a, const char *b) {
				while (*a && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			struct Pattern {
					const char *key;
					const char *others; ///< « a|b|c » : ce qu'on ecrit a la place
					bool structure;		///< un motif net (briques...) : il a son masque, pas de quantite
					float32 scale;		///< quand elle n'est pas dite
			};

			const Pattern kPatterns[] = {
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
				{"quadrillage", "grille|joints_de_dalles|calepinage", true,
				 4.f}, // les joints seuls : des dalles dans une matiere pleine
				{"lames", "lame|planches|planche|lattes", true, 8.f},
				{"damier", "echiquier|cases", true, 8.f},
				{"bandes", "bande|lignes|rayures_droites|ondes", true, 8.f},
				{"cellules", "cellule|ecailles|pierres|paves|galets", true, 6.f},
				{"tissage", "tisse|trame|fils|toile", true, 64.f},
			};

			const Pattern *Find(const char *word) {
				const NkString m = NkTexNormalize(word);
				if (m.Empty())
					return nullptr;
				for (const Pattern &k : kPatterns) {
					if (Equals(k.key, m.CStr()))
						return &k;
					NkString one;
					for (const char *p = k.others;; ++p) {
						if (*p && *p != '|') {
							one.Append(*p);
							continue;
						}
						if (one == m)
							return &k;
						one = NkString();
						if (!*p)
							break;
					}
				}
				return nullptr;
			}

			NkString Number3(float32 v) { // trois decimales suffisent, et se relisent dans un fichier
				return NkTexWriteNumber(math::NkFloor(v * 1000.f + 0.5f) / 1000.f);
			}

			/// Les lignes de commandes : « @ » est le nom de la couche.
			struct Lines {
					NkString t, name;

					void Said(const char *l, const char *a = "", const char *b = "", const char *c = "",
							  const char *d = "") {
						const char *const pieces[] = {l, a, b, c, d};
						for (const char *s : pieces)
							for (; *s; ++s)
								if (*s == '@')
									t.Append(name);
								else
									t.Append(*s);
						t.Append('\n');
					}
			};
		} // namespace

		uint32 NkTexOverlayMeasures() {
			KeptSet &su = GetKeptSet();
			threading::NkScopedLockMutex lock(su.lock);
			return su.measures;
		}

		const char *NkTexOverlayPatterns() {
			return "taches|rayures|coulures|veines|craquelures|creux|aretes|grain|points|briques|carreaux|quadrillage|"
				   "lames|damier|bandes|cellules|tissage";
		}

		const char *NkTexOverlayPattern(const char *word) {
			const Pattern *m = Find(word);
			return m ? m->key : nullptr;
		}

		namespace {
			/// 1. LE MOTIF, et 2. LA QUANTITE : les noeuds qui donnent le masque d'une couche. `value` : la prise qui
			/// le porte.
			bool LinesPattern(const NkTexDocument &d, const Pattern &mo, float32 e, float32 quantity, int32 seed,
							  const NkString &top, bool topR, Lines &L, NkString &value, NkString &identity,
							  NkString &rep) {
				const NkString G = NkTexWriteNumber((float32)seed), G1 = NkTexWriteNumber((float32)seed + 1.f);
				auto Integer = [](float32 v, float32 pas, float32 mini, float32 maxi) {
					v = pas * math::NkFloor(v / pas + 0.5f);
					return NkTexWriteNumber(v < mini ? mini : (v > maxi ? maxi : v));
				};
				const NkString E = Integer(e, 1.f, 1.f, 256.f);

				// ── 1. LE MOTIF, et le noeud qui en porte la valeur ──────────────────
				value = NkString("@_motif");
				if (Equals(mo.key, "taches"))
					L.Said("ajouter bruit @_motif octaves=6 echelle_x=", E.CStr(), (NkString(" echelle_y=") + E).CStr(),
						   " graine=", G.CStr());
				else if (Equals(mo.key, "grain"))
					L.Said("ajouter bruit @_motif octaves=2 echelle_x=", E.CStr(), (NkString(" echelle_y=") + E).CStr(),
						   " graine=", G.CStr());
				else if (Equals(mo.key, "rayures"))
					L.Said("ajouter bruit @_motif octaves=3 echelle_x=2 echelle_y=", E.CStr(), " graine=", G.CStr());
				else if (Equals(mo.key, "coulures"))
					L.Said("ajouter bruit @_motif octaves=4 echelle_y=2 echelle_x=", E.CStr(), " graine=", G.CStr());
				else if (Equals(mo.key,
								"veines")) { // la ou un bruit passe par sa moyenne : de longs filets qui se croisent
					L.Said("ajouter bruit @_bruit octaves=6 echelle_x=", E.CStr(), (NkString(" echelle_y=") + E).CStr(),
						   " graine=", G.CStr());
					L.Said("ajouter math @_ecart operation=difference b=0.5");
					L.Said("ajouter niveaux @_motif blanc=0.25 sortie_bas=1 sortie_haut=0");
					L.Said("relier @_bruit -> @_ecart.a");
					L.Said("relier @_ecart -> @_motif.entree");
				} else if (Equals(mo.key, "craquelures")) { // le bord de cellules, tordu
					L.Said("ajouter cellules @_cellules desordre=1 echelle_x=", E.CStr(),
						   (NkString(" echelle_y=") + E).CStr(), " graine=", G.CStr());
					L.Said("ajouter bruit @_bruit octaves=5 echelle_x=", Integer(2.f * e, 1.f, 1.f, 256.f).CStr(),
						   (NkString(" echelle_y=") + Integer(2.f * e, 1.f, 1.f, 256.f)).CStr(), " graine=", G1.CStr());
					L.Said("ajouter deformation @_tordu force=0.03");
					L.Said("ajouter niveaux @_motif blanc=0.3 sortie_bas=1 sortie_haut=0");
					L.Said("relier @_cellules.bords -> @_tordu.entree");
					L.Said("relier @_bruit -> @_tordu.champ");
					L.Said("relier @_tordu -> @_motif.entree");
				} else if (Equals(mo.key, "points")) {
					L.Said("ajouter forme @_point taille=0.9");
					L.Said("ajouter repartition @_motif taille=0.8 taille_alea=0.5 colonnes=",
						   Integer(e, 1.f, 1.f, 64.f).CStr(),
						   (NkString(" rangees=") + Integer(e, 1.f, 1.f, 64.f)).CStr(), " graine=", G.CStr());
					L.Said("relier @_point.profil -> @_motif.motif");
				} else if (Equals(mo.key, "relief")) { // les hauts : la hauteur elle-meme
					L.Said("ajouter niveaux @_motif");
					L.Said("relier ", top.CStr(), " -> @_motif.entree");
				} else if (Equals(mo.key,
								  "occlusion")) { // ce que la lumiere atteint mal : sous la moyenne de ses voisins
					L.Said("ajouter flou @_flou rayon=0.03");
					L.Said("ajouter math @_motif operation=soustraire");
					L.Said("relier ", top.CStr(), " -> @_flou.entree");
					L.Said("relier @_flou -> @_motif.a");
					L.Said("relier ", top.CStr(), " -> @_motif.b");
				} else if (Equals(mo.key, "creux") || Equals(mo.key, "aretes")) {
					if (!topR) {
						rep.Append("le motif ");
						rep.Append(mo.key);
						rep.Append(" lit le relief, et rien n'est relie a sortie.hauteur : prendre motif=taches, ou "
								   "relier une hauteur d'abord.");
						return false;
					}
					const bool hollow = Equals(mo.key, "creux");
					L.Said("ajouter bruit @_bruit octaves=6 echelle_x=", E.CStr(), (NkString(" echelle_y=") + E).CStr(),
						   " graine=", G.CStr());
					if (hollow) {
						L.Said("ajouter flou @_flou rayon=0.004");
						L.Said("ajouter inverser @_relief_lu");
						L.Said("relier ", top.CStr(), " -> @_flou.entree");
						L.Said("relier @_flou -> @_relief_lu.entree");
					} else { // pres d'une arete, la hauteur s'ecarte de sa moyenne voisine
						L.Said("ajouter flou @_flou rayon=0.008");
						L.Said("ajouter math @_ecart operation=difference");
						L.Said("ajouter niveaux @_relief_lu blanc=0.3");
						L.Said("relier ", top.CStr(), " -> @_flou.entree");
						L.Said("relier ", top.CStr(), " -> @_ecart.a");
						L.Said("relier @_flou -> @_ecart.b");
						L.Said("relier @_ecart -> @_relief_lu.entree");
					}
					L.Said("ajouter math @_motif operation=moyenne");
					L.Said("relier @_relief_lu -> @_motif.a");
					L.Said("relier @_bruit -> @_motif.b");
				} else if (Equals(mo.key, "briques")) { // une brique est trois fois plus longue que haute
					L.Said(
						"ajouter briques @_motif joint=0.012 adouci=0.004 colonnes=", Integer(e, 1.f, 1.f, 64.f).CStr(),
						(NkString(" rangees=") + Integer(3.f * e, 2.f, 2.f, 128.f)).CStr(), " graine=", G.CStr());
					value = NkString("@_motif.masque");
					identity = NkString("@_motif.identite");
				} else if (Equals(mo.key, "carreaux")) {
					L.Said("ajouter briques @_motif decalage=0 joint=0.006 adouci=0.002 colonnes=",
						   Integer(e, 1.f, 1.f, 128.f).CStr(),
						   (NkString(" rangees=") + Integer(e, 1.f, 1.f, 128.f)).CStr(), " graine=", G.CStr());
					value = NkString("@_motif.masque");
					identity = NkString("@_motif.identite");
				} else if (Equals(mo.key, "quadrillage")) {
					L.Said("ajouter briques @_motif decalage=0 joint=0.006 adouci=0.002 colonnes=",
						   Integer(e, 1.f, 1.f, 128.f).CStr(),
						   (NkString(" rangees=") + Integer(e, 1.f, 1.f, 128.f)).CStr(), " graine=", G.CStr());
					L.Said("ajouter inverser @_masque");
					L.Said("relier @_motif.masque -> @_masque.entree");
					value = NkString("@_masque");
				} else if (Equals(mo.key, "lames")) {
					L.Said("ajouter briques @_motif sens=vertical rangees=2 decalage=0.37 decalage_alea=0.2 "
						   "joint=0.004 adouci=0.003 colonnes=",
						   Integer(e, 1.f, 1.f, 128.f).CStr(), " graine=", G.CStr());
					value = NkString("@_motif.masque");
					identity = NkString("@_motif.identite");
				} else if (Equals(mo.key, "damier"))
					L.Said("ajouter damier @_motif colonnes=", Integer(e, 2.f, 2.f, 256.f).CStr(),
						   " rangees=", Integer(e, 2.f, 2.f, 256.f).CStr());
				else if (Equals(mo.key, "bandes"))
					L.Said("ajouter onde @_motif profil=creneau repeter_x=", E.CStr());
				else if (Equals(mo.key, "tissage")) {
					L.Said("ajouter tissage @_motif fils_x=", Integer(e, 4.f, 4.f, 256.f).CStr(),
						   (NkString(" fils_y=") + Integer(e, 4.f, 4.f, 256.f)).CStr(), " graine=", G.CStr());
					value = NkString("@_motif.hauteur");
				} else { // cellules : le bord des cellules fait le joint
					L.Said("ajouter cellules @_motif echelle_x=", E.CStr(), (NkString(" echelle_y=") + E).CStr(),
						   " graine=", G.CStr());
					L.Said("ajouter seuil @_masque bas=0.03 haut=0.1");
					L.Said("relier @_motif.bords -> @_masque.entree");
					value = NkString("@_masque");
					identity = NkString("@_motif.identite");
				}

				// ── 2. LA QUANTITE : le seuil est le quantile du motif, mesure ici ───
				if (!mo.structure && quantity < 0.999f) {
					NkTexDocument trial; // le motif d'une couche peut lire la hauteur du document
					NkString r, t0;
					d.Write(t0);
					trial.Read(t0.CStr());
					NkTexMaps ca;
					const NkTexImage *im = nullptr;
					NkString nm = L.name;
					nm.Append("_motif");
					bool ready = !trial.ExecuteText(L.t.CStr(), r);
					if (ready) { // la sortie d'essai ne lit que le motif : une pile de calques ne se recalcule pas pour
								 // un masque
						static const char *const kSockets[] = {"couleur", "rugosite",  "metal",
															   "hauteur", "occlusion", "normale"};
						NkString mute;
						for (const char *q : kSockets)
							trial.Execute((NkString("delier sortie.") + NkString(q)).CStr(), mute);
						ready = trial.Execute((NkString("relier ") + nm + NkString(" -> sortie.couleur")).CStr(), r);
					}
					NkString t1;
					trial.Write(t1, false);
					Distribution m;
					m.key = Fingerprint(t1, nm);
					KeptSet &su = GetKeptSet();
					if (ready) {
						threading::NkScopedLockMutex lock(su.lock);
						for (const Distribution &q : su.r)
							if (q.key == m.key)
								m = q;
					}
					if (!m.n) {
						if (ready && trial.Compute(256, ca, &r))
							im = trial.evaluator.ImageOf(trial.FindNode(nm.CStr()));
						if (!im) {
							rep.Append("couche impossible : ");
							rep.Append(r);
							return false;
						}
						m.n = im->w * im->h;
						for (int32 y = 0; y < im->h; ++y)
							for (int32 x = 0; x < im->w; ++x) {
								const int32 k = (int32)(im->Gray(x, y) * (float32)kCells);
								++m.h[(usize)(k < 0 ? 0 : (k >= kCells ? kCells - 1 : k))];
							}
						threading::NkScopedLockMutex lock(su.lock);
						su.r[su.measures++ % 8u] = m;
					}
					const uint32 *const h = m.h;
					const int32 n = m.n;
					auto Quantile = [&](float32 q) {
						const uint32 but = (uint32)(q * (float32)n);
						uint32 s2 = 0;
						for (int32 k = 0; k < kCells; ++k)
							if ((s2 += h[(usize)k]) > but)
								return ((float32)k + 0.5f) / (float32)kCells;
						return 1.f;
					};
					const float32 t = Quantile(1.f - quantity);
					float32 soft = 0.12f * (Quantile(0.9f) - Quantile(0.1f)); // un bord net, qui garde sa dentelle
					soft = soft < 0.002f ? 0.002f : soft;
					L.Said("ajouter seuil @_masque bas=", Number3(t - soft).CStr(), " haut=", Number3(t + soft).CStr());
					L.Said("relier @_motif -> @_masque.entree");
					value = NkString("@_masque");
				}
				return true;
			}
		} // namespace

		bool NkTexMaskText(const NkTexDocument &d, const char *name, const char *pattern, float32 quantity,
						   float32 scale, int32 seed, const char *height, const char *occlusion, NkString &lines,
						   NkString &value, NkString &rep) {
			static const Pattern kRelief{"relief", "", false, 1.f}, kOcclusion{"occlusion", "", false, 1.f};
			const NkString wanted = NkTexNormalize(pattern);
			const Pattern *mo = Equals(wanted.CStr(), "relief")		 ? &kRelief
								: Equals(wanted.CStr(), "occlusion") ? &kOcclusion
																	 : Find(pattern);
			if (!mo) {
				rep.Append("masque inconnu « ");
				rep.Append(pattern);
				rep.Append(" ». Permis : aucun|relief|occlusion|");
				rep.Append(NkTexOverlayPatterns());
				return false;
			}
			if ((mo == &kRelief || (mo == &kOcclusion && !occlusion[0])) && !height[0]) {
				rep.Append("le masque ");
				rep.Append(mo->key);
				rep.Append(" lit le relief, et rien dessous n'en a : prendre un motif (taches), ou donner d'abord du "
						   "relief a un calque plus bas.");
				return false;
			}
			Lines L;
			L.name = NkString(name);
			NkString identity;
			if (!LinesPattern(d, *mo, scale > 0.f ? scale : mo->scale, quantity, seed,
							  NkString(mo == &kOcclusion && occlusion[0] ? occlusion : height), height[0] != 0, L,
							  value, identity, rep))
				return false;
			if (!mo->structure && quantity >= 0.999f)
				value = NkString();													// tout est couvert
			for (const char *p = value.CStr(); *p && value.CStr()[0] == '@'; ++p) { // « @ » se lit maintenant
				value = L.name + NkString(value.CStr() + 1);
				break;
			}
			if (!value.Empty())
				lines.Append(L.t);
			return true;
		}

		bool NkTexOverlayText(const NkTexDocument &d, const NkTexOverlay &c, NkString &lines, NkString &rep) {
			const Pattern *mo = Find(c.pattern.CStr());
			if (!mo) {
				rep.Append("motif inconnu « ");
				rep.Append(c.pattern);
				rep.Append(" ». Permis : ");
				rep.Append(NkTexOverlayPatterns());
				return false;
			}
			const NkTexPreset *material = c.material.Empty() ? nullptr : NkTexFindPreset(c.material.CStr());
			if (!material && !c.aColor && c.roughness < 0.f && c.metal < 0.f && !c.aRelief) {
				rep.Append("une couche change au moins une chose : couleur=#rrggbb, rugosite=0.9, metal=1, relief=0.3, "
						   "ou matiere=<un modele>");
				return false;
			}
			const graph::NkNodeGraph &g = d.Graph();
			const graph::NkNodeId so = d.FindNode("sortie");
			const graph::NkNode *s = g.Find(so);

			// Ce qui alimente une carte de la sortie : « noeud.prise », ou une constante.
			auto Source = [&](const char *map, const char *fallback, bool &reliee) {
				const graph::NkLink *l = g.IncomingOf(so, s->FindSocket(map, graph::NkSocketDir::NK_SocketDir_Input));
				reliee = l != nullptr;
				if (l) {
					const graph::NkNode *n = g.Find(l->fromNode);
					NkString o = n->label;
					o.Append(".");
					o.Append(n->sockets[(usize)l->fromSocket].name);
					return o;
				}
				const graph::NkGraphValue *v = g.SocketDefault(so, map, graph::NkSocketDir::NK_SocketDir_Input);
				if (v && v->IsSet())
					return v->numbers.Size() >= 3 ? NkTexWriteColor(v->numbers.Data())
												  : NkTexWriteNumber(v->numbers[0]);
				return NkString(fallback);
			};
			bool colR = false, roughR = false, setR = false, topR = false;
			const NkString col = Source("couleur", "0.5", colR), rough = Source("rugosite", "0.5", roughR),
						   set = Source("metal", "0", setR), top = Source("hauteur", "0.5", topR);

			Lines L;
			{ // un nom libre, pour le noeud comme pour ses voisins
				const NkString wanted = c.name.Empty() ? NkString(mo->key) : c.name;
				L.name = wanted;
				auto Taken = [&](const NkString &n) {
					NkString m = n;
					m.Append("_motif");
					return d.FindNode(n.CStr()) != graph::NK_NODE_INVALID ||
						   d.FindNode(m.CStr()) != graph::NK_NODE_INVALID;
				};
				for (uint32 i = 2; Taken(L.name); ++i) {
					char b[96];
					NkSnprintf(b, sizeof(b), "%s%u", wanted.CStr(), i);
					L.name = NkString(b);
				}
			}
			const int32 seed = c.seed >= 0 ? c.seed : 300 + 17 * (int32)g.NodeCount();
			auto Integer = [](float32 v, float32 pas, float32 mini, float32 maxi) {
				v = pas * math::NkFloor(v / pas + 0.5f);
				return NkTexWriteNumber(v < mini ? mini : (v > maxi ? maxi : v));
			};
			const float32 e = c.scale > 0.f ? c.scale : mo->scale;
			const NkString G1 = NkTexWriteNumber((float32)seed + 1.f);
			NkString value, identity;
			if (!LinesPattern(d, *mo, e, c.quantity, seed, top, topR, L, value, identity, rep))
				return false;
			const bool full = !mo->structure && c.quantity >= 0.999f;
			if (full)
				L.t = NkString(); // tout est couvert : le motif ne servirait a personne
			auto Place = [&](const char *noeud, const NkString &source, bool reliee, const char *map) {
				// l'ancienne source devient le fond de la couche
				NkString f("relier ");
				if (reliee)
					f.Append(source);
				else {
					f = NkString("regler ");
					f.Append(noeud);
					f.Append(" fond=");
					f.Append(source);
					L.Said(f.CStr());
				}
				if (reliee)
					L.Said(f.CStr(), " -> ", noeud, ".fond");
				if (!full)
					L.Said("relier ", value.CStr(), " -> ", noeud, ".masque");
				L.Said("relier ", noeud, " -> sortie.", map);
			};

			// ── 3 bis. UNE VRAIE MATIERE : le modele de la bibliotheque, entier, sous le masque ──
			if (material) {
				NkTexDocument md; // a part, pour recevoir d'abord sa couleur et son echelle
				NkString r, t;
				md.Execute((NkString("modele ") + c.material).CStr(), r);
				if (c.aColor) {
					float32 a[3], b[3];
					for (int32 k = 0; k < 3; ++k) {
						a[k] = c.color[k] * 0.55f;
						b[k] = c.color[k] * 1.5f > 1.f ? 1.f : c.color[k] * 1.5f;
					}
					md.Execute((NkString("palette ") + NkTexWriteColor(a) + NkString(" ") + NkTexWriteColor(c.color) +
								NkString(" ") + NkTexWriteColor(b))
								   .CStr(),
							   r);
				}
				md.Write(t, false);
				// ses noeuds changent de nom (« lierre_m_feuille ») ; ce qui allait a sa sortie est garde a part
				NkString to[4], fixed[4];
				static const char *const kMaps[4] = {"couleur", "rugosite", "metal", "hauteur"};
				const char *p = t.CStr();
				while (*p) {
					NkVector<NkString> w;
					NkString word;
					bool inside = false;
					for (; *p && *p != '\n'; ++p) {
						inside = *p == '"' ? !inside : inside;
						if (*p == ' ' && !inside) {
							w.PushBack(word);
							word = NkString();
						} else
							word.Append(*p);
					}
					w.PushBack(word);
					if (*p)
						++p;
					const bool add = Equals(w[0].CStr(), "ajouter"), rule = Equals(w[0].CStr(), "regler"),
							   linked = Equals(w[0].CStr(), "relier");
					if (w.Size() < 3 || (!add && !rule && !linked))
						continue;
					if ((rule && Equals(w[1].CStr(), "sortie")) || (add && Equals(w[1].CStr(), "sortie"))) {
						for (usize k = 2; k < w.Size(); ++k)
							for (int32 q = 0; q < 4; ++q) {
								const NkString key = NkString(kMaps[q]) + NkString("=");
								if (w[k].StartsWith(key.CStr()))
									fixed[q] = NkString(w[k].CStr() + key.Length());
							}
						continue;
					}
					const NkString pre = L.name + NkString("_m_");
					if (linked) {
						if (w.Size() < 4)
							continue;
						bool output = false;
						for (int32 q = 0; q < 4; ++q)
							if (w[3] == NkString("sortie.") + NkString(kMaps[q])) {
								to[q] = pre + w[1];
								output = true;
							}
						if (output || w[3].StartsWith("sortie"))
							continue;
						L.Said("relier ", (pre + w[1]).CStr(), " -> ", (pre + w[3]).CStr());
						continue;
					}
					NkString l = add ? w[0] + NkString(" ") + w[1] + NkString(" ") + pre + w[2]
									 : w[0] + NkString(" ") + pre + w[1];
					for (usize k = add ? 3 : 2; k < w.Size(); ++k)
						l = l + NkString(" ") + w[k];
					L.Said(l.CStr());
				}
				if (c.roughness >= 0.f) {
					to[1] = NkString();
					fixed[1] = Number3(c.roughness);
				}
				static const char *const kNodes[4] = {"@", "@_rugosite", "@_metal", "@_relief"};
				const NkString *const sources[4] = {&col, &rough, &set, &top};
				const bool linkedFlags[4] = {colR, roughR, setR, topR};
				for (int32 q = 0; q < 4; ++q) {
					if (q == 2 && to[q].Empty() && fixed[q].Empty() && !setR && Equals(set.CStr(), "0"))
						continue; // ni l'une ni l'autre n'est du metal
					if (to[q].Empty())
						L.Said("ajouter melange ", kNodes[q],
							   " dessus=", fixed[q].Empty() ? (q == 2 ? "0" : "0.5") : fixed[q].CStr());
					else {
						L.Said("ajouter melange ", kNodes[q]);
						L.Said("relier ", to[q].CStr(), " -> ", kNodes[q], ".dessus");
					}
					Place(kNodes[q], *sources[q], linkedFlags[q], kMaps[q]);
				}
			}

			// ── 3. LES CARTES ────────────────────────────────────────────────────
			const bool relief = material ? false : c.aRelief ? c.relief != 0.f : (mo->structure && !topR);
			NkString grains("@_nuance");
			if (!material && (c.aColor || relief)) { // la couche n'est pas un aplat : un bruit la fait vivre
				const NkString F = Integer(mo->structure ? 8.f * e : 3.f * e, 1.f, 4.f,
										   64.f); // au-dela, la nuance devient une neige d'ecran
				L.Said("ajouter bruit ", identity.Empty() ? "@_nuance" : "@_grain",
					   (NkString(" octaves=5 echelle_x=") + F).CStr(), (NkString(" echelle_y=") + F).CStr(),
					   (NkString(" graine=") + G1).CStr());
				if (!identity.Empty()) { // chaque brique a son ton
					grains = NkString("@_grain");
					L.Said("ajouter math @_nuance operation=moyenne");
					L.Said("relier ", identity.CStr(), " -> @_nuance.a");
					L.Said("relier @_grain -> @_nuance.b");
				}
			}
			if (!material && c.aColor) {
				float32 a[3], b[3];
				for (int32 k = 0; k < 3; ++k) {
					a[k] = c.color[k] * 0.58f;
					b[k] = c.color[k] * 1.36f;
				}
				L.Said("ajouter rampe @_teinte arrets=\"0.25 ", NkTexWriteColor(a).CStr(), "; 0.75 ",
					   NkTexWriteColor(b).CStr(), "\"");
				L.Said("ajouter melange @", c.opacity < 1.f ? " opacite=" : "",
					   c.opacity < 1.f ? Number3(c.opacity).CStr() : "");
				L.Said("relier @_nuance -> @_teinte.entree");
				L.Said("relier @_teinte -> @.dessus");
				Place("@", col, colR, "couleur");
			}
			if (!material && c.roughness >= 0.f) {
				L.Said("ajouter melange @_rugosite dessus=", Number3(c.roughness).CStr());
				Place("@_rugosite", rough, roughR, "rugosite");
			}
			const bool metalBelow = setR || !Equals(set.CStr(), "0");
			if (!material &&
				(c.metal >= 0.f || (metalBelow && c.aColor))) { // une rouille sur un metal n'est plus du metal
				L.Said("ajouter melange @_metal dessus=", Number3(c.metal >= 0.f ? c.metal : 0.f).CStr());
				Place("@_metal", set, setR, "metal");
			}
			if (relief) {
				const float32 r = c.aRelief ? c.relief : 0.6f;
				L.Said("ajouter melange @_relief mode=", r < 0.f ? "soustraire" : "ajouter",
					   " opacite=", Number3(r < 0.f ? -r : r).CStr());
				L.Said("relier ", grains.CStr(), " -> @_relief.dessus");
				Place("@_relief", top, topR, "hauteur");
			}

			// ── 4. LE GROUPE : la couche se lit, et se retire, d'un nom ──────────
			NkTexDocument finished;
			NkString r, t0;
			d.Write(t0);
			finished.Read(t0.CStr());
			if (finished.ExecuteText(L.t.CStr(), r)) {
				rep.Append("couche impossible : ");
				rep.Append(r);
				return false;
			}
			NkString group("grouper \"@\"");
			for (uint32 i = 0; i < finished.Graph().RawNodeCount(); ++i) {
				const graph::NkNode *n = finished.Graph().RawNodeAt(i);
				if (n && n->alive && d.FindNode(n->label.CStr()) == graph::NK_NODE_INVALID) {
					group.Append(" ");
					group.Append(n->label);
				}
			}
			L.Said(group.CStr());
			lines.Append(L.t);
			return true;
		}

	} // namespace textures
} // namespace nkentseu
