// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexStack.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// La pile de calques : la lire dans le graphe, l'y écrire (voir NkTexStack.h).
//
// ÉCRIRE, C'EST REFAIRE LES FILS. Toute commande lit la pile, change la LISTE, puis Write() reprend chaque carte
// depuis la base : fond du premier calque, fond du second..., sortie. Ajouter, ranger, sortir d'un dossier et retirer
// n'ont donc pas chacun leur façon de recoudre un graphe.

#include "NKTexture/NkTexStack.h"
#include "NKTexture/NkTexSettings.h"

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
			const char *const kChannels[NK_TEX_CHANNELS] = {"couleur", "rugosite", "metal", "hauteur", "occlusion"};
			const char *const kSuffixes[NK_TEX_CHANNELS] = {"", "_rugosite", "_metal", "_relief",
															"_occlusion"}; ///< les noms de la « couche »
			const char *const kFilters = "teinte|niveaux|flou|inverser|seuil|rampe|mosaique|transformer";

			bool Equals(const char *a, const char *b) {
				while (*a && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			NkString NameOwn(const char *s) {
				const NkString n = NkTexNormalize(s);
				NkString o;
				for (const char *p = n.CStr(); *p; ++p)
					o.Append(((*p >= 'a' && *p <= 'z') || (*p >= '0' && *p <= '9')) ? *p : '_');
				return o;
			}

			/// Le rang de `word` dans « a|b|c » ; -1 : il n'y est pas.
			int32 RankList(const char *list, const char *word) {
				NkString one;
				int32 i = 0;
				for (const char *p = list;; ++p) {
					if (*p && *p != '|') {
						one.Append(*p);
						continue;
					}
					if (Equals(one.CStr(), word))
						return i;
					++i;
					one = NkString();
					if (!*p)
						return -1;
				}
			}

			NkString WordList(const char *list, int32 rank) {
				NkString one;
				for (const char *p = list;; ++p) {
					if (*p && *p != '|') {
						one.Append(*p);
						continue;
					}
					if (!rank-- || !*p)
						return one;
					one = NkString();
				}
			}

			// ── LES RÉGLAGES MUETS DU « melange » ────────────────────────────────
			const NkTexSetting &Setting(const char *name) {
				static const NkTexKind *m = NkTexFindKind("melange");
				return m->settings[m->FindSetting(name)];
			}

			float32 ReadNumber(const NkNodeGraph &g, NkNodeId n, const char *name) {
				const NkGraphValue *v = g.FindProp(n, name);
				return v && v->numbers.Size() ? v->numbers[0] : Setting(name).fallback;
			}

			bool ReadYes(const NkNodeGraph &g, NkNodeId n, const char *name) {
				const NkGraphValue *v = g.FindProp(n, name);
				return !v || !Equals(v->text.CStr(), "non");
			}

			NkString ReadText(const NkNodeGraph &g, NkNodeId n, const char *name) {
				const NkGraphValue *v = g.FindProp(n, name);
				return v ? v->text : NkString();
			}

			// À leur défaut, ils s'effacent : fermer puis rouvrir l'œil rend le document d'avant, au caractère près.
			void PlaceNumber(NkNodeGraph &g, NkNodeId n, const char *name, float32 v) {
				if (v == Setting(name).fallback)
					g.RemoveProp(n, name);
				else
					g.SetProp(n, name, graph::NkValueReal(g.FindType(NK_TT_REAL), v));
			}

			void PlaceText(NkNodeGraph &g, NkNodeId n, const char *name, const NkString &v, const char *fallback) {
				if (Equals(v.CStr(), fallback))
					g.RemoveProp(n, name);
				else
					g.SetProp(n, name, graph::NkValueText(g.FindType(NK_TT_TEXT), v.CStr()));
			}

			void PlaceYes(NkNodeGraph &g, NkNodeId n, const char *name, bool yes) {
				PlaceText(g, n, name, NkString(yes ? "oui" : "non"), "oui");
			}

			// ── CE QUI ALIMENTE UNE PRISE ────────────────────────────────────────
			struct Source {
					NkNodeId of = NK_NODE_INVALID;
					NkString socket;
					float32 v[3] = {0.f, 0.f, 0.f};
					uint32 n = 1; ///< 1 : un gris, 3 : une couleur
			};

			Source Gray(float32 x) {
				Source s;
				s.v[0] = s.v[1] = s.v[2] = x;
				return s;
			}

			Source Thread(NkNodeId of, const char *socket) {
				Source s;
				s.of = of;
				s.socket = NkString(socket);
				return s;
			}

			Source SourceOf(const NkNodeGraph &g, NkNodeId id, const char *input) {
				const NkNode *n = g.Find(id);
				const NkTexKind *nat = NkTexFindKind(n->type.CStr());
				if (const graph::NkLink *l = g.IncomingOf(id, n->FindSocket(input, NkSocketDir::NK_SocketDir_Input)))
					return Thread(l->fromNode, g.Find(l->fromNode)->sockets[(usize)l->fromSocket].name.CStr());
				Source s = Gray(nat->inputs[nat->FindInput(input)].fallback);
				if (const NkGraphValue *v = g.SocketDefault(id, input, NkSocketDir::NK_SocketDir_Input))
					if (v->IsSet() && v->numbers.Size()) {
						s.n = v->numbers.Size() >= 3 ? 3u : 1u;
						for (uint32 k = 0; k < 3; ++k)
							s.v[k] = v->numbers[(usize)(s.n == 3 ? k : 0)];
					}
				return s;
			}

			void Disconnect(NkNodeGraph &g, NkNodeId id, const char *input) {
				if (const graph::NkLink *l =
						g.IncomingOf(id, g.Find(id)->FindSocket(input, NkSocketDir::NK_SocketDir_Input)))
					g.Disconnect(l->id);
			}

			bool Connect(NkNodeGraph &g, NkNodeId id, const char *input, const Source &s) {
				Disconnect(g, id, input);
				if (s.of != NK_NODE_INVALID)
					return g.Connect(s.of, s.socket.CStr(), id, input) == graph::NkLinkError::NK_LinkError_OK;
				const NkTexKind *nat = NkTexFindKind(g.Find(id)->type.CStr());
				const NkTexSocket &p = nat->inputs[nat->FindInput(input)];
				NkGraphValue v; // la valeur du catalogue ne s'écrit pas : le document d'avant le calque revient au
								// caractère près
				if (s.n == 3 && p.color)
					v = graph::NkValueVec(g.FindType(NK_TT_COLOR), s.v, 3);
				else {
					const float32 gray = s.n == 3 ? 0.2126f * s.v[0] + 0.7152f * s.v[1] + 0.0722f * s.v[2] : s.v[0];
					if (gray != p.fallback)
						v = graph::NkValueReal(g.FindType(NK_TT_GRAY), gray);
				}
				g.SetSocketDefault(id, input, NkSocketDir::NK_SocketDir_Input, v);
				return true;
			}

			// ── « CE QU'IL Y A DESSOUS » ─────────────────────────────────────────
			/// La carte que cette entrée lit sous son calque ; -1 : elle ne suit pas la pile.
			int32 Follows(const NkNodeGraph &g, NkNodeId id, const char *input) {
				const NkString t = ReadText(g, id, NK_TP_BELOW);
				NkString key, val;
				bool right = false;
				for (const char *p = t.CStr();; ++p) {
					if (*p && *p != ' ') {
						if (*p == '=')
							right = true;
						else
							(right ? val : key).Append(*p);
						continue;
					}
					if (Equals(key.CStr(), input))
						return NkTexChannelOf(val.CStr());
					key = val = NkString();
					right = false;
					if (!*p)
						return -1;
				}
			}

			void Note(NkNodeGraph &g, NkNodeId id, const char *input, uint32 q) {
				if (Follows(g, id, input) >= 0)
					return;
				const NkString t = ReadText(g, id, NK_TP_BELOW);
				g.SetProp(
					id, NK_TP_BELOW,
					graph::NkValueText(g.FindType(NK_TT_TEXT), (t + NkString(t.Empty() ? "" : " ") + NkString(input) +
																NkString("=") + NkString(kChannels[q]))
																   .CStr()));
			}

			// ── LIRE ─────────────────────────────────────────────────────────────
			NkNodeId Output(const NkNodeGraph &g) {
				for (uint32 i = 0; i < g.RawNodeCount(); ++i)
					if (const NkNode *n = g.RawNodeAt(i))
						if (n->alive && Equals(n->type.CStr(), "sortie"))
							return n->id;
				return NK_NODE_INVALID;
			}

			/// Les nœuds d'un groupe, sauf la sortie. `f` peut changer le graphe.
			template <class F> void Members(const NkNodeGraph &g, const NkString &title, F f) {
				const NkString lui = NameOwn(title.CStr());
				for (uint32 k = 0; k < g.RawNodeCount(); ++k) {
					const NkNode *n = g.RawNodeAt(k);
					const NkGraphValue *gr = n && n->alive ? g.FindProp(n->id, NK_TP_GROUP) : nullptr;
					if (gr && NameOwn(gr->text.CStr()) == lui && !Equals(n->type.CStr(), "sortie"))
						f(n->id);
				}
			}

			/// « aretes 0.3 0 712 non » : le masque tel qu'il a été demandé.
			void ReadMaskSaid(const NkString &t, NkTexLayer &c) {
				NkString word[5];
				usize k = 0;
				for (const char *p = t.CStr(); *p && k < 5; ++p)
					if (*p == ' ')
						++k;
					else
						word[k].Append(*p);
				float32 x = -1.f;
				if (k < 4)
					return;
				c.pattern = word[0];
				(void)NkTexReadNumber(word[1].CStr(), c.quantity);
				(void)NkTexReadNumber(word[2].CStr(), c.scale);
				(void)NkTexReadNumber(word[3].CStr(), x);
				c.seed = (int32)x;
				c.inverse = Equals(word[4].CStr(), "oui");
			}

			/// Ce qu'un calque pose : son genre, l'image qui le montre, son masque.
			void Describe(const NkNodeGraph &g, NkTexLayer &c) {
				Members(g, c.name, [&](NkNodeId) {
					// Compte les nœuds membres de la couche.
					++c.nodes;
				});
				bool plain = false;
				c.category = NkTexLayerCategory::NK_TexLayerCategory_Color;
				for (uint32 q = 0; q < NK_TEX_CHANNELS; ++q) {
					if (c.channels[q].node == NK_NODE_INVALID)
						continue;
					if (c.mask == NK_NODE_INVALID)
						c.mask = SourceOf(g, c.channels[q].node, "masque").of;
					if (c.pattern.Empty() && c.mask != NK_NODE_INVALID)
						ReadMaskSaid(ReadText(g, c.channels[q].node, "masque_dit"), c);
					const Source s = SourceOf(g, c.channels[q].node, "dessus");
					if (s.of == NK_NODE_INVALID) {
						for (uint32 k = 0; k < 3 && !plain; ++k)
							c.plain[k] = s.v[k];
						plain = true;
						continue;
					}
					const NkNode *n = g.Find(s.of);
					const bool material = n->label.Find("_m_", 0) != NkString::npos;
					if (c.content != NK_NODE_INVALID || (plain && !material))
						continue; // une couleur unie qui a du relief reste une couleur
					c.content = s.of;
					c.category = material							 ? NkTexLayerCategory::NK_TexLayerCategory_Material
								 : g.FindProp(s.of, NK_TP_BELOW)	 ? NkTexLayerCategory::NK_TexLayerCategory_Setting
								 : !Equals(n->type.CStr(), "image")	 ? NkTexLayerCategory::NK_TexLayerCategory_Pattern
								 : ReadText(g, s.of, "role").Empty() ? NkTexLayerCategory::NK_TexLayerCategory_Image
																	 : NkTexLayerCategory::NK_TexLayerCategory_Paint;
				}
			}

			/// Remonte les cinq cartes depuis la sortie : les calques trouvés (bas vers haut) et la matière de base.
			void Read(const NkNodeGraph &g, NkVector<NkTexLayer> &out, Source (&base)[NK_TEX_CHANNELS]) {
				out.Clear();
				const NkNodeId so = Output(g);
				if (so == NK_NODE_INVALID)
					return;
				NkVector<NkTexLayer> heap; // dans l'ordre où on les trouve
				NkVector<int32> chain[NK_TEX_CHANNELS];
				for (uint32 q = 0; q < NK_TEX_CHANNELS; ++q) {
					NkVector<int32> top; // du haut vers le bas
					Source s = SourceOf(g, so, kChannels[q]);
					for (;;) {
						const NkNode *n = s.of == NK_NODE_INVALID ? nullptr : g.Find(s.of);
						const NkGraphValue *gr =
							n && Equals(n->type.CStr(), "melange") ? g.FindProp(n->id, NK_TP_GROUP) : nullptr;
						if (!gr)
							break;
						int32 k = NkTexFindLayer(heap, gr->text.CStr());
						if (k >= 0 && heap[(usize)k].channels[q].node != NK_NODE_INVALID)
							break; // deux mélanges du même groupe à la suite : le second est de la matière, pas un
								   // calque
						if (k < 0) {
							k = (int32)heap.Size();
							NkTexLayer c;
							c.name = gr->text;
							c.visible = ReadYes(g, n->id, "visible");
							c.opacity = ReadNumber(g, n->id, "calque");
							c.folder = ReadText(g, n->id, "dossier");
							c.folderVisible = ReadYes(g, n->id, "dossier_visible");
							c.folderOpacity = ReadNumber(g, n->id, "dossier_opacite");
							c.rank = (int32)ReadNumber(g, n->id, "rang");
							heap.PushBack(c);
						}
						NkTexLayerChannel &ca = heap[(usize)k].channels[q];
						ca.node = n->id;
						ca.active = ReadYes(g, n->id, "canal");
						ca.opacity = ReadNumber(g, n->id, "opacite");
						const int32 m = RankList(Setting("mode").text, ReadText(g, n->id, "mode").CStr());
						ca.mode = m < 0 ? 0 : m;
						top.PushBack(k);
						s = SourceOf(g, n->id, "fond");
					}
					base[q] = s;
					for (usize i = top.Size(); i-- > 0;)
						chain[q].PushBack(top[i]);
				}
				// L'ordre de la pile est celui de ses cartes ; « rang » ne départage que deux calques qui n'en
				// partagent aucune.
				NkVector<uint8> taken;
				taken.Resize(heap.Size(), (uint8)0);
				for (usize done = 0; done < heap.Size(); ++done) {
					int32 choice = -1, fallback = -1;
					for (usize i = 0; i < heap.Size(); ++i) {
						if (taken[i])
							continue;
						fallback = fallback < 0 ? (int32)i : fallback;
						bool free = true;
						for (uint32 q = 0; q < NK_TEX_CHANNELS && free; ++q)
							for (usize k = 0; heap[i].channels[q].node != NK_NODE_INVALID && k < chain[q].Size() &&
											  chain[q][k] != (int32)i;
								 ++k)
								free = free && taken[(usize)chain[q][k]];
						if (free && (choice < 0 || heap[i].rank < heap[(usize)choice].rank))
							choice = (int32)i;
					}
					choice = choice < 0 ? fallback : choice; // des cartes qui se contredisent (fils tirés à la main)
					taken[(usize)choice] = 1;
					out.PushBack(heap[(usize)choice]);
				}
				for (usize i = 0; i < out.Size(); ++i)
					Describe(g, out[i]);
			}
		} // namespace

		const char *NkTexChannel(uint32 q) {
			return kChannels[q < NK_TEX_CHANNELS ? q : 0];
		}

		int32 NkTexChannelOf(const char *word) {
			const NkString m = NkTexNormalize(word);
			for (uint32 q = 0; q < NK_TEX_CHANNELS; ++q)
				if (Equals(kChannels[q], m.CStr()))
					return (int32)q;
			return Equals(m.CStr(), "relief") ? 3 : Equals(m.CStr(), "color") ? 0 : -1;
		}

		const char *NkTexLayerCategoryName(NkTexLayerCategory g) {
			static const char *const k[] = {"couleur", "matiere", "image", "motif", "reglage", "peinture"};
			return k[(uint32)g];
		}

		const char *NkTexStackFilters() {
			return kFilters;
		}

		void NkTexMutationStack(int32 what) {
			sMutation = what;
		}

		void NkTexReadStack(const NkTexDocument &d, NkVector<NkTexLayer> &out) {
			Source base[NK_TEX_CHANNELS];
			Read(d.Graph(), out, base);
		}

		int32 NkTexFindLayer(const NkVector<NkTexLayer> &stack, const char *name) {
			const NkString v = NameOwn(name);
			for (usize i = 0; i < stack.Size(); ++i)
				if (NameOwn(stack[i].name.CStr()) == v)
					return (int32)i;
			return -1;
		}

		void NkTexStackText(const NkTexDocument &d, NkString &o) {
			NkVector<NkTexLayer> p;
			NkTexReadStack(d, p);
			if (p.Empty()) {
				o.Append("aucun calque : la matiere de base seule.");
				return;
			}
			auto Said = [&](const char *a, const NkString &b = NkString(), const char *c = "") {
				o.Append(a);
				o.Append(b);
				o.Append(c);
			};
			Said("calques, du haut vers le bas :\n");
			for (usize i = p.Size(); i-- > 0;) {
				const NkTexLayer &c = p[i];
				Said("\"", c.name, "\" ");
				Said(NkTexLayerCategoryName(c.category));
				Said(c.visible ? " opacite=" : " cache opacite=", NkTexWriteNumber(c.opacity));
				for (uint32 q = 0; q < NK_TEX_CHANNELS; ++q) {
					const NkTexLayerChannel &k = c.channels[q];
					if (k.node == NK_NODE_INVALID)
						continue;
					Said(" | ", NkString(kChannels[q]), " ");
					Said("", k.active ? WordList(Setting("mode").text, k.mode) : NkString("coupe"), " ");
					Said("", NkTexWriteNumber(k.opacity));
				}
				if (c.mask != NK_NODE_INVALID && c.pattern.Empty())
					Said(" | masque ", d.Graph().Find(c.mask)->label);
				else if (c.mask != NK_NODE_INVALID) {
					Said(" | masque ", c.pattern, c.inverse ? " inverse" : "");
					Said(" quantite=", NkTexWriteNumber(c.quantity));
				}
				if (!c.folder.Empty())
					Said(" | dossier \"", c.folder, c.folderVisible ? "\"" : "\" (cache)");
				Said("\n");
			}
			Said("(tout en bas : la matiere de base)");
		}

		// ── ÉCRIRE ───────────────────────────────────────────────────────────────
		struct NkTexStackEditor {
				NkTexDocument &d;
				NkNodeGraph &g;
				NkString &rep;
				NkNodeId so = NK_NODE_INVALID;
				Source base[NK_TEX_CHANNELS];
				NkVector<NkTexLayer> c;		 ///< bas vers haut
				NkVector<NkNodeId> mOf, mTo; ///< la dernière copie : un nœud, et sa copie

				NkTexStackEditor(NkTexDocument &doc, NkString &r) : d(doc), g(doc.mE.g), rep(r) {
					Reload();
				}

				bool Not(const char *a, const char *b = "", const char *q = "") {
					rep.Append(a);
					rep.Append(b);
					rep.Append(q);
					return false;
				}

				template <class F> void Blends(const NkTexLayer &q, F f) const {
					for (uint32 k = 0; k < NK_TEX_CHANNELS; ++k)
						if (q.channels[k].node != NK_NODE_INVALID)
							f(q.channels[k].node);
				}

				/// Ce qu'un calque de ce rang a sous lui, sur cette carte.
				Source Below(uint32 q, usize rank) const {
					Source s = base[q];
					for (usize i = 0; i < rank && i < c.Size(); ++i)
						if (c[i].channels[q].node != NK_NODE_INVALID)
							s = Thread(c[i].channels[q].node, "sortie");
					return s;
				}

				/// Les entrées d'un nœud qui ont un fil : (nom, nœud d'où il vient, prise).
				template <class F> void Child(NkNodeId id, F f) const {
					for (usize k = 0; k < g.Find(id)->sockets.Size(); ++k) {
						const NkNode *n = g.Find(id);
						const graph::NkLink *l =
							n->sockets[k].dir == NkSocketDir::NK_SocketDir_Input ? g.IncomingOf(id, (int32)k) : nullptr;
						if (!l)
							continue;
						const NkString input = n->sockets[k].name,
									   socket = g.Find(l->fromNode)->sockets[(usize)l->fromSocket].name;
						f(input, l->fromNode, socket);
					}
				}

				/// Lit la pile, et NOTE les entrées qui lisent ce qu'il y a dessous (les masques des couches d'avant).
				void Reload() {
					so = Output(g);
					Read(g, c, base);
					for (usize i = 0; i < c.Size(); ++i)
						Members(g, c[i].name, [&](NkNodeId id) {
							const bool blend = Equals(g.Find(id)->type.CStr(), "melange");
							Child(id, [&](const NkString &input, NkNodeId de, const NkString &socket) {
								static const uint32 kOrder[NK_TEX_CHANNELS] = {3, 0, 1, 2,
																			   4}; // un masque lit d'abord le relief
								for (uint32 k = 0; k < NK_TEX_CHANNELS && !(blend && Equals(input.CStr(), "fond"));
									 ++k) {
									const Source b = Below(kOrder[k], i);
									if (b.of == de && b.socket == socket)
										return Note(g, id, input.CStr(), kOrder[k]);
								}
							});
						});
				}

				/// Refait les fils des cinq cartes d'après la liste.
				bool Write() {
					for (usize i = 0; i < c.Size(); ++i)
						Blends(c[i], [&](NkNodeId id) {
							PlaceNumber(g, id, "rang", (float32)i);
							PlaceYes(g, id, "visible", c[i].visible);
							PlaceNumber(g, id, "calque", c[i].opacity);
							PlaceText(g, id, "dossier", c[i].folder, "");
							PlaceYes(g, id, "dossier_visible", c[i].folder.Empty() || c[i].folderVisible);
							PlaceNumber(g, id, "dossier_opacite", c[i].folder.Empty() ? 1.f : c[i].folderOpacity);
						});
					if (sMutation == 1)
						return true;

					struct Input {
							NkNodeId id;
							NkString name;
							uint32 q;
							usize rank;
					};

					NkVector<Input> follow;
					for (usize i = 0; i < c.Size() && sMutation != 2; ++i)
						Members(g, c[i].name, [&](NkNodeId id) {
							for (usize k = 0; k < g.Find(id)->sockets.Size(); ++k) {
								const graph::NkSocket &s = g.Find(id)->sockets[k];
								const int32 q =
									s.dir == NkSocketDir::NK_SocketDir_Input ? Follows(g, id, s.name.CStr()) : -1;
								if (q >= 0)
									follow.PushBack(Input{id, s.name, (uint32)q, i});
							}
						});
					// tout débrancher d'abord : un ordre intermédiaire ferait un cycle qui n'existe pas
					for (usize k = 0; k < follow.Size(); ++k)
						Disconnect(g, follow[k].id, follow[k].name.CStr());
					for (uint32 q = 0; q < NK_TEX_CHANNELS; ++q) {
						Disconnect(g, so, kChannels[q]);
						for (usize i = 0; i < c.Size(); ++i)
							if (c[i].channels[q].node != NK_NODE_INVALID)
								Disconnect(g, c[i].channels[q].node, "fond");
					}
					bool ok = true;
					for (uint32 q = 0; q < NK_TEX_CHANNELS; ++q) {
						for (usize i = 0; i < c.Size(); ++i)
							if (c[i].channels[q].node != NK_NODE_INVALID)
								ok = Connect(g, c[i].channels[q].node, "fond", Below(q, i)) && ok;
						ok = Connect(g, so, kChannels[q], Below(q, c.Size())) && ok;
					}
					for (usize k = 0; k < follow.Size(); ++k)
						ok = Connect(g, follow[k].id, follow[k].name.CStr(), Below(follow[k].q, follow[k].rank)) && ok;
					return ok ? true
							  : Not("ce rangement ferait une boucle : un noeud d'un calque du bas lit un calque du "
									"haut.");
				}

				// ── les noms ─────────────────────────────────────────────────────
				/// Un début de nom que personne ne porte (« rouille », puis « rouille2 »).
				NkString Free(const char *wanted) const {
					const NkString v = NameOwn(wanted).Empty() ? NkString("calque") : NameOwn(wanted);
					for (uint32 k = 1;; ++k) {
						const NkString e = k == 1 ? v : v + NkTexWriteNumber((float32)k), rest = e + NkString("_");
						bool taken = false;
						for (uint32 i = 0; i < g.RawNodeCount() && !taken; ++i) {
							const NkNode *n = g.RawNodeAt(i);
							taken = n && n->alive && (n->label == e || n->label.StartsWith(rest.CStr()));
						}
						if (!taken)
							return e;
					}
				}

				/// Ce titre est-il celui d'un groupe, d'un calque ou d'un dossier ?
				bool Taken(const char *title) const {
					const NkString v = NameOwn(title);
					bool yes = false;
					Members(g, v, [&](NkNodeId) {
						// Un seul membre suffit à répondre oui.
						yes = true;
					});
					for (usize i = 0; i < c.Size(); ++i)
						yes = yes || (!c[i].folder.Empty() && NameOwn(c[i].folder.CStr()) == v);
					return yes;
				}

				NkString TitleFree(const NkString &wanted) const {
					const NkString v = NameOwn(wanted.CStr()).Empty() ? NkString("Calque") : wanted;
					NkString t = v;
					for (uint32 k = 2; Taken(t.CStr()); ++k)
						t = v + NkString(" ") + NkTexWriteNumber((float32)k);
					return t;
				}

				/// Le début des noms de ses nœuds.
				NkString Root(const NkTexLayer &q) const {
					for (uint32 k = 0; k < NK_TEX_CHANNELS; ++k) {
						if (q.channels[k].node == NK_NODE_INVALID)
							continue;
						const NkString l = g.Find(q.channels[k].node)->label, s(kSuffixes[k]);
						const bool ends =
							l.Length() > s.Length() && Equals(l.CStr() + (l.Length() - s.Length()), s.CStr());
						return ends ? NkString(l.CStr(), l.Length() - s.Length()) : l;
					}
					return NameOwn(q.name.CStr());
				}

				void Group(NkNodeId id, const NkString &title) {
					g.SetProp(id, NK_TP_GROUP, graph::NkValueText(g.FindType(NK_TT_TEXT), title.CStr()));
				}

				/// Groupe sous `title` tout ce qui est né depuis le nœud de rang `before`.
				void GroupNes(uint32 before, const NkString &title) {
					for (uint32 i = before; i < g.RawNodeCount(); ++i)
						if (g.RawNodeAt(i) && g.RawNodeAt(i)->alive)
							Group(g.RawNodeAt(i)->id, title);
				}

				NkNodeId New(const char *type, const NkString &name, const NkString &title) {
					const NkNodeId id = d.AddNode(*NkTexFindKind(type), name.CStr());
					Group(id, title);
					return id;
				}

				/// Le mélange du calque sur cette carte ; fait s'il manque, avec le masque des autres.
				NkNodeId Channel(NkTexLayer &q, uint32 k) {
					if (q.channels[k].node == NK_NODE_INVALID) {
						Source m = Gray(1.f);
						NkString said;
						Blends(q, [&](NkNodeId id) {
							m = SourceOf(g, id, "masque");
							said = ReadText(g, id, "masque_dit");
						});
						q.channels[k].node = New("melange", Root(q) + NkString(kSuffixes[k]), q.name);
						static const float32 kStart[NK_TEX_CHANNELS] = {0.5f, 0.5f, 0.f, 0.5f, 1.f};
						Connect(g, q.channels[k].node, "dessus", Gray(kStart[k]));
						Connect(g, q.channels[k].node, "masque", m);
						PlaceText(g, q.channels[k].node, "masque_dit", said, "");
					}
					PlaceYes(g, q.channels[k].node, "canal", q.channels[k].active = true);
					return q.channels[k].node;
				}

				void Cut(NkTexLayer &q, uint32 k) {
					if (q.channels[k].node != NK_NODE_INVALID)
						PlaceYes(g, q.channels[k].node, "canal", q.channels[k].active = false);
				}

				/// Retire, dans ce calque, les nœuds que plus personne ne lit (un masque remplacé).
				void Cleanup(const NkTexLayer &q, NkNodeId start) {
					NkVector<NkNodeId> file;
					file.PushBack(start);
					for (usize i = 0; i < file.Size(); ++i) {
						const NkNodeId id = file[i];
						const NkGraphValue *gr = g.Find(id) ? g.FindProp(id, NK_TP_GROUP) : nullptr;
						bool keep = !gr || !(NameOwn(gr->text.CStr()) == NameOwn(q.name.CStr()));
						for (uint32 k = 0; k < g.LinkCount() && !keep; ++k)
							keep = g.LinkAt(k) && g.LinkAt(k)->fromNode == id;
						if (keep)
							continue;
						Child(id, [&](const NkString &, NkNodeId de, const NkString &) {
							// Retient chaque nœud branché en entrée.
							file.PushBack(de);
						});
						g.RemoveNode(id);
					}
				}

				bool Apply(const NkString &lines) {
					NkString e;
					++d.mBatch; // un lot factice, comme « modele » : un seul cran, celui d'Execute
					const uint32 refusal = d.ExecuteText(lines.CStr(), e);
					--d.mBatch;
					return refusal ? Not("calque impossible : ", e.CStr()) : true;
				}

				// ── les masques ──────────────────────────────────────────────────
				bool Hide(usize i, const char *patternRaw, float32 quantity, float32 scale, int32 seed, bool inverse) {
					NkTexLayer &q = c[i];
					const NkString pattern = NkTexNormalize(patternRaw);
					auto Text = [&](const Source &s) {
						return s.of == NK_NODE_INVALID ? NkString() : g.Find(s.of)->label + NkString(".") + s.socket;
					};
					const bool none = pattern.Empty() || Equals(pattern.CStr(), "aucun") ||
									  Equals(pattern.CStr(), "non") || Equals(pattern.CStr(), "tout");
					const Source h = Below(3, i), o = Below(4, i);
					if (seed < 0) // changer sa quantité ne change pas ses taches
						seed = q.pattern == pattern && q.seed >= 0 ? q.seed : 700 + 13 * (int32)g.NodeCount();
					const bool readOcclusion = Equals(pattern.CStr(), "occlusion") && o.of != NK_NODE_INVALID;
					NkString lines, value;
					const NkString name = Free((Root(q) + NkString("_mq")).CStr());
					if (!none && !NkTexMaskText(d, name.CStr(), pattern.CStr(), quantity, scale, seed, Text(h).CStr(),
												Text(o).CStr(), lines, value, rep))
						return false;
					if (!value.Empty() && inverse) {
						lines = lines + NkString("ajouter inverser ") + name + NkString("_inverse\nrelier ") + value +
								NkString(" -> ") + name + NkString("_inverse.entree\n");
						value = name + NkString("_inverse.sortie");
					}
					NkNodeId old = NK_NODE_INVALID;
					Blends(q, [&](NkNodeId id) {
						old = old == NK_NODE_INVALID ? SourceOf(g, id, "masque").of : old;
						Disconnect(g, id, "masque");
					});
					const uint32 before = g.RawNodeCount();
					if (!Apply(lines))
						return false;
					GroupNes(before, q.name);
					for (uint32 k = before; k < g.RawNodeCount(); ++k) // ce qu'il lit dessous le suivra
						if (g.RawNodeAt(k) && g.RawNodeAt(k)->alive) {
							const NkNodeId id = g.RawNodeAt(k)->id;
							Child(id, [&](const NkString &input, NkNodeId de, const NkString &) {
								if (de == h.of || de == o.of)
									Note(g, id, input.CStr(), readOcclusion ? 4u : 3u);
							});
						}
					Source s = Gray(1.f);
					if (!value.Empty()) {
						NkString head, socket;
						bool pt = false;
						for (const char *p = value.CStr(); *p; ++p)
							if (*p == '.')
								pt = true;
							else
								(pt ? socket : head).Append(*p);
						const NkNodeId of = d.FindNode(head.CStr());
						s = Thread(of, pt ? socket.CStr() : NkTexFindKind(g.Find(of)->type.CStr())->outputs[0].name);
					}
					const NkString said = value.Empty() ? NkString()
														: pattern + NkString(" ") + NkTexWriteNumber(quantity) +
															  NkString(" ") + NkTexWriteNumber(scale) + NkString(" ") +
															  NkTexWriteNumber((float32)seed) +
															  NkString(inverse ? " oui" : " non");
					Blends(q, [&](NkNodeId id) {
						Connect(g, id, "masque", s);
						PlaceText(g, id, "masque_dit", said, "");
					});
					if (old != NK_NODE_INVALID)
						Cleanup(q, old);
					return true;
				}

				// ── les réglages d'un calque ─────────────────────────────────────
				bool Number(const char *key, const NkString &v, float32 minimum, float32 maximum, float32 &x) {
					float32 read = 0.f;
					if (NkTexReadNumber(v.CStr(), read) && read >= minimum && read <= maximum) {
						x = read;
						return true;
					}
					Not(key, " attend un nombre de ", NkTexWriteNumber(minimum).CStr());
					Not(" a ", NkTexWriteNumber(maximum).CStr());
					return Not(" (recu « ", v.CStr(), " »).");
				}

				bool Yes(const char *key, const NkString &v, bool &x) {
					const NkString m = NkTexNormalize(v.CStr());
					const int32 r = RankList("oui|1|true|non|0|false", m.CStr());
					if (r >= 0) {
						x = r < 3;
						return true;
					}
					Not(key, " attend oui ou non");
					return Not(" (recu « ", v.CStr(), " »).");
				}

				/// « couleur,relief » ; faux : un mot n'est pas une carte.
				bool Maps(const NkString &v, bool (&wanted)[NK_TEX_CHANNELS]) {
					NkString one;
					for (bool &q : wanted)
						q = false;
					const NkString l = NkTexNormalize(v.CStr());
					for (const char *p = l.CStr();; ++p) {
						if ((*p >= 'a' && *p <= 'z') || *p == '_') {
							one.Append(*p);
							continue;
						}
						const int32 e = NkTexChannelOf(one.CStr());
						if (e < 0 && !one.Empty())
							return Not("carte inconnue « ", one.CStr(),
									   " ». Permis : couleur, rugosite, metal, hauteur, occlusion.");
						if (e >= 0)
							wanted[e] = true;
						one = NkString();
						if (!*p)
							return true;
					}
				}

				bool Adjust(usize i, const NkString &keyRaw, const NkString &v) {
					NkTexLayer &q = c[i];
					NkString key, rest;
					bool pt = false;
					const NkString n = NkTexNormalize(keyRaw.CStr());
					for (const char *p = n.CStr(); *p; ++p)
						if (*p == '.' && !pt)
							pt = true;
						else
							(pt ? rest : key).Append(*p);
					const int32 k = pt ? NkTexChannelOf(rest.CStr()) : -1;
					if (pt && k < 0)
						return Not("carte inconnue « ", rest.CStr(),
								   " ». Permis : couleur, rugosite, metal, hauteur, occlusion.");
					float32 x = 0.f;
					bool yes = false;
					auto Touch = [&]() {
						if (k < 0 || q.channels[k].node != NK_NODE_INVALID)
							return true;
						return Not("ce calque ne touche pas cette carte : d'abord « canal.", kChannels[k], "=oui ».");
					};
					if (Equals(key.CStr(), "visible") && !pt)
						return Yes("visible", v, q.visible);
					if (Equals(key.CStr(), "opacite")) {
						if (!Number("opacite", v, 0.f, 1.f, x) || !Touch())
							return false;
						if (k < 0)
							q.opacity = x;
						else
							PlaceNumber(g, q.channels[k].node, "opacite", q.channels[k].opacity = x);
						return true;
					}
					if (Equals(key.CStr(), "mode")) {
						const NkString m = NkTexNormalize(v.CStr());
						if (RankList(Setting("mode").text, m.CStr()) < 0)
							return Not("mode inconnu. Permis : ", Setting("mode").text, ".");
						if (!Touch())
							return false;
						const bool all =
							k < 0 &&
							q.channels[0].node == NK_NODE_INVALID; // sans carte nommée : celle qu'on voit, la couleur
						for (uint32 e = 0; e < NK_TEX_CHANNELS; ++e)
							if (q.channels[e].node != NK_NODE_INVALID && (all || (int32)e == (k < 0 ? 0 : k)))
								PlaceText(g, q.channels[e].node, "mode", m, "normal");
						return true;
					}
					if (Equals(key.CStr(), "canal") && k >= 0) {
						if (!Yes("canal", v, yes))
							return false;
						if (yes)
							Channel(q, (uint32)k);
						else
							Cut(q, (uint32)k);
						return true;
					}
					if (Equals(key.CStr(), "canaux")) {
						bool wanted[NK_TEX_CHANNELS];
						if (!Maps(v, wanted))
							return false;
						for (uint32 e = 0; e < NK_TEX_CHANNELS; ++e)
							if (wanted[e])
								Channel(q, e);
							else
								Cut(q, e);
						return true;
					}
					if (Equals(key.CStr(), "relief") &&
						!pt) { // une épaisseur : le calque monte (ou creuse) là où il est posé
						if (!Number("relief", v, -1.f, 1.f, x))
							return false;
						const bool fresh = q.channels[3].node == NK_NODE_INVALID;
						const NkNodeId id = Channel(q, 3);
						if (fresh)
							Connect(g, id, "dessus", Gray(1.f));
						PlaceText(g, id, "mode", NkString(x < 0.f ? "soustraire" : "ajouter"), "normal");
						PlaceNumber(g, id, "opacite", q.channels[3].opacity = x < 0.f ? -x : x);
						return true;
					}
					const int32 map = pt ? -1 : NkTexChannelOf(key.CStr());
					if (map == 0) {
						Source u;
						u.n = 3;
						if (!NkTexReadColor(v.CStr(), u.v))
							return Not("couleur attend #rrggbb ou un nom de couleur (recu « ", v.CStr(), " »).");
						const NkNodeId id = Channel(q, 0);
						const Source s = SourceOf(g, id, "dessus");
						if (s.of == NK_NODE_INVALID)
							return Connect(g, id, "dessus", u);
						const NkString type =
							g.Find(s.of)
								->type; // une rampe, une couleur unie : elle prend la couleur et garde ses nuances
						if (Equals(type.CStr(), "rampe") || Equals(type.CStr(), "uniforme"))
							return d.SetSetting(s.of, "couleur", v.CStr(), rep);
						return Not("ce calque tient sa couleur du noeud « ", g.Find(s.of)->label.CStr(),
								   " » : poser par-dessus un calque « reglage » (filtre=teinte), ou regler ce noeud.");
					}
					if (map > 0) {
						if (!Number(kChannels[map], v, 0.f, 1.f, x))
							return false;
						const NkNodeId id = Channel(q, (uint32)map), old = SourceOf(g, id, "dessus").of;
						Connect(g, id, "dessus", Gray(x));
						if (old != NK_NODE_INVALID)
							Cleanup(q, old);
						return true;
					}
					// le reste est un réglage de ce qu'il pose : « saturation=0.5 » sur un calque de teinte
					bool found = false;
					for (uint32 e = 0; e < NK_TEX_CHANNELS && !pt; ++e) {
						const Source s = q.channels[e].node == NK_NODE_INVALID
											 ? Source()
											 : SourceOf(g, q.channels[e].node, "dessus");
						if (s.of == NK_NODE_INVALID ||
							NkTexFindKind(g.Find(s.of)->type.CStr())->FindSetting(key.CStr()) < 0)
							continue;
						found = true;
						if (!d.SetSetting(s.of, key.CStr(), v.CStr(), rep))
							return false;
					}
					return found ? true
								 : Not("un calque n'a pas de reglage « ", keyRaw.CStr(),
									   " ». Permis : opacite, visible, mode, canal.<carte>, canaux, couleur, rugosite, "
									   "metal, relief, occlusion.");
				}

				// ── ranger ───────────────────────────────────────────────────────
				/// Les rangs que ce nom désigne : un calque, ou tous ceux d'un dossier.
				bool Aim(const char *name, NkVector<usize> &out, bool *folder = nullptr) {
					const int32 k = NkTexFindLayer(c, name);
					if (folder)
						*folder = k < 0;
					if (k >= 0)
						out.PushBack((usize)k);
					for (usize i = 0; i < c.Size() && k < 0; ++i)
						if (!c[i].folder.Empty() && NameOwn(c[i].folder.CStr()) == NameOwn(name))
							out.PushBack(i);
					if (!out.Empty())
						return true;
					Not("aucun calque ni dossier « ", name, " ».");
					for (usize i = 0; i < c.Size(); ++i)
						Not(i ? ", " : " Calques : ", c[i].name.CStr());
					return Not(c.Empty() ? " La pile est vide : « pile ajouter couleur \"Nom\" couleur=#rrggbb »."
										 : ".");
				}

				/// Les rangs `who` passent juste au-dessus du rang `orElse` (-1 : tout en bas).
				void Move(const NkVector<usize> &who, int32 orElse) {
					NkVector<NkTexLayer> n;
					auto Place = [&]() {
						for (usize k = 0; k < who.Size(); ++k)
							n.PushBack(c[who[k]]);
					};
					if (orElse < 0)
						Place();
					for (usize i = 0; i < c.Size(); ++i) {
						bool part = false;
						for (usize k = 0; k < who.Size(); ++k)
							part = part || who[k] == i;
						if (!part)
							n.PushBack(c[i]);
						if ((int32)i == orElse)
							Place();
					}
					c = n;
				}

				void Adopt(NkTexLayer &q, const NkTexLayer *of) {
					q.folder = of ? of->folder : NkString();
					q.folderVisible = of ? of->folderVisible : true;
					q.folderOpacity = of ? of->folderOpacity : 1.f;
				}

				/// Le rang le plus haut (ou le plus bas) du dossier du calque `i` ; lui-même s'il n'en a pas.
				int32 Tip(usize i, bool top) const {
					const int32 step = top ? 1 : -1;
					int32 k = (int32)i;
					while (!c[i].folder.Empty() && k + step >= 0 && k + step < (int32)c.Size() &&
						   c[(usize)(k + step)].folder == c[i].folder)
						k += step;
					return k;
				}

				bool Reorder(const char *verb, const char *name, const char *other) {
					NkVector<usize> who, la;
					bool folder = false, toFolder = false;
					if (!Aim(name, who, &folder))
						return false;
					const bool on = Equals(verb, "sur");
					if (on || Equals(verb, "sous")) {
						if (!Aim(other, la, &toFolder))
							return false;
						usize target = on ? la[la.Size() - 1] : la[0];
						if (folder && !toFolder) // un dossier ne se range pas DANS un autre : au-dessus, ou au-dessous
							target = (usize)Tip(target, on);
						for (usize k = 0; k < who.Size(); ++k)
							if (who[k] == target && !(toFolder && !folder))
								return Not("un calque ne se range pas par rapport a lui-meme.");
						if (!folder)
							Adopt(c[who[0]], toFolder ? nullptr : &c[target]);
						Move(who, on ? (int32)target : (int32)target - 1);
						return true;
					}
					const bool top = Equals(verb, "monter");
					const int32 v = top ? (int32)who[who.Size() - 1] + 1 : (int32)who[0] - 1;
					const bool inside = v >= 0 && v < (int32)c.Size();
					NkTexLayer &q = c[who[0]];
					if (!folder && !q.folder.Empty() && (!inside || !(c[(usize)v].folder == q.folder))) {
						Adopt(q, nullptr); // au bord de son dossier : il en sort, à la même place
						return true;
					}
					if (!inside)
						return Not(top ? "il est deja tout en haut."
									   : "il est deja tout en bas (au-dessus de la matiere de base).");
					if (!folder && q.folder.Empty() && !c[(usize)v].folder.Empty()) {
						Adopt(q, &c[(usize)v]); // il entre dans le dossier voisin
						return true;
					}
					const int32 jump = folder ? Tip((usize)v, top) : v;
					Move(who, top ? jump : jump - 1);
					return true;
				}

				bool Classify(const char *name, const char *folder) {
					NkVector<usize> who;
					bool isFolder = false;
					if (!Aim(name, who, &isFolder))
						return false;
					if (isFolder)
						return Not("« ", name, " » est deja un dossier : un dossier ne va pas dans un dossier.");
					const usize i = who[0];
					if (!folder[0] || Equals(NkTexNormalize(folder).CStr(), "aucun")) {
						const int32 top = Tip(i, true);
						Adopt(c[i], nullptr);
						Move(who, top);
						return true;
					}
					int32 last = -1;
					for (usize k = 0; k < c.Size(); ++k)
						if (k != i && !c[k].folder.Empty() && NameOwn(c[k].folder.CStr()) == NameOwn(folder))
							last = (int32)k;
					if (last >= 0) {
						Adopt(c[i], &c[(usize)last]);
						Move(who, last);
						return true;
					}
					if (Taken(folder)) // un dossier neuf : il lui faut un nom à lui
						return Not("« ", folder,
								   " » est deja le nom d'un calque ou d'un groupe : choisir un autre nom de dossier.");
					const int32 top = Tip(i, true);
					Adopt(c[i], nullptr);
					c[i].folder = NkString(folder);
					Move(who, top);
					return true;
				}

				// ── ajouter, dupliquer, retirer ──────────────────────────────────
				NkNodeId Copy(NkNodeId id) const {
					for (usize i = 0; i < mOf.Size(); ++i)
						if (mOf[i] == id)
							return mTo[i];
					return NK_NODE_INVALID;
				}

				/// Copie les nœuds choisis et les fils entre eux. `s` peut être notre propre graphe : rien n'y est tenu
				/// par adresse.
				template <class C, class N>
				void CopyNodes(const NkNodeGraph &s, const NkString &title, C chosen, N named) {
					mOf.Clear();
					mTo.Clear();
					const uint32 howmany = s.RawNodeCount();
					for (uint32 i = 0; i < howmany; ++i) {
						if (!s.RawNodeAt(i) || !s.RawNodeAt(i)->alive || !chosen(*s.RawNodeAt(i)))
							continue;
						const NkNode old = *s.RawNodeAt(i);
						const NkNodeId id = New(old.type.CStr(), named(old), title);
						for (usize k = 0; k < old.props.Size(); ++k)
							if (!Equals(old.props[k].name.CStr(), NK_TP_GROUP))
								g.SetProp(id, old.props[k].name.CStr(), old.props[k].value);
						if (const NkGraphValue *p = g.FindProp(
								id, NK_TP_SOCKETS)) // les prises ouvertes sur ses reglages : sans elles, il en manque
							d.SetSockets(id, NkString(p->text).CStr());
						for (usize k = 0; k < old.sockets.Size(); ++k)
							g.Find(id)->sockets[k].defaultValue = old.sockets[k].defaultValue;
						mOf.PushBack(old.id);
						mTo.PushBack(id);
					}
					for (usize i = 0; i < mOf.Size(); ++i)
						for (usize k = 0; k < s.Find(mOf[i])->sockets.Size(); ++k) {
							const NkNode *n = s.Find(mOf[i]);
							const graph::NkLink *l = n->sockets[k].dir == NkSocketDir::NK_SocketDir_Input
														 ? s.IncomingOf(n->id, (int32)k)
														 : nullptr;
							if (!l)
								continue;
							const NkNodeId lui = Copy(l->fromNode),
										   of = lui == NK_NODE_INVALID && &s == &g ? l->fromNode : lui;
							const NkString socket = s.Find(l->fromNode)->sockets[(usize)l->fromSocket].name,
										   input = n->sockets[k].name;
							if (of != NK_NODE_INVALID)
								g.Connect(of, socket.CStr(), mTo[i], input.CStr());
						}
				}

				/// Une matière de la bibliothèque, entière : la même image qu'elle, seule.
				bool PlaceMaterial(NkTexLayer &q, const char *key, const NkString &root) {
					NkTexDocument md;
					NkString r;
					if (!md.Execute((NkString("modele ") + NkString(key)).CStr(), r))
						return Not(r.CStr());
					const NkNodeGraph &s = md.Graph();
					const NkNodeId end = Output(s);
					CopyNodes(
						s, q.name, [&](const NkNode &n) { return n.id != end; },
						[&](const NkNode &n) {
							// Le nom du nœud copié porte le préfixe de la couche.
							return root + NkString("_m_") + n.label;
						});
					for (uint32 k = 0; k < NK_TEX_CHANNELS; ++k) {
						Source u = SourceOf(s, end, kChannels[k]);
						const NkGraphValue *v = s.SocketDefault(end, kChannels[k], NkSocketDir::NK_SocketDir_Input);
						if (u.of == NK_NODE_INVALID && !(v && v->IsSet()) && k == 4)
							continue; // elle ne dit rien de l'occlusion : celle du dessous reste
						q.channels[k].node = New("melange", root + NkString(kSuffixes[k]), q.name);
						u.of = u.of != NK_NODE_INVALID ? Copy(u.of) : u.of;
						Connect(g, q.channels[k].node, "dessus", u);
					}
					return true;
				}

				bool Duplicate(const char *name, NkString &title) {
					NkVector<usize> who, fresh;
					bool folder = false;
					if (!Aim(name, who, &folder))
						return false;
					if (folder)
						return Not("un dossier ne se duplique pas : dupliquer ses calques un par un.");
					NkTexLayer q = c[who[0]];
					title = TitleFree(title.Empty() ? q.name + NkString(" copie") : title);
					const NkString root = Root(q), freshCopy = Free(title.CStr()), lui = NameOwn(q.name.CStr());
					CopyNodes(
						g, title,
						[&](const NkNode &n) {
							const NkGraphValue *gr = g.FindProp(n.id, NK_TP_GROUP);
							return gr && NameOwn(gr->text.CStr()) == lui && !Equals(n.type.CStr(), "sortie");
						},
						[&](const NkNode &n) {
							return freshCopy + (n.label.StartsWith(root.CStr())
													? NkString(n.label.CStr() + root.Length())
													: NkString("_") + n.label);
						});
					q.name = title;
					for (NkTexLayerChannel &k : q.channels)
						k.node = k.node != NK_NODE_INVALID ? Copy(k.node) : k.node;
					c.PushBack(q);
					fresh.PushBack(c.Size() - 1);
					Move(fresh, (int32)who[0]);
					return true;
				}

				bool Remove(const char *name) {
					NkVector<usize> who;
					if (!Aim(name, who))
						return false;
					NkVector<NkTexLayer> rest;
					NkVector<NkNodeId> dead;
					for (usize i = 0; i < c.Size(); ++i) {
						bool part = false;
						for (usize k = 0; k < who.Size(); ++k)
							part = part || who[k] == i;
						if (part)
							Members(g, c[i].name, [&](NkNodeId id) {
								// Les membres sont notés, puis retirés après le parcours.
								dead.PushBack(id);
							});
						else
							rest.PushBack(c[i]);
					}
					c = rest;
					if (!Write())
						return false;
					for (usize i = 0; i < dead.Size(); ++i)
						g.RemoveNode(dead[i]);
					return true;
				}

				bool Add(const NkString &categoryRaw, NkString &title, const NkVector<NkString> &key,
						 const NkVector<NkString> &val) {
					enum { MATIERE, FILE, PATTERN, FILTER, MASK, ABOVE, FOLDER, BELOW, DITS };

					NkString said[DITS]; // ce qui fait le calque ; le reste se règle ensuite
					const int32 category = RankList("couleur|matiere|image|motif|reglage|peinture",
													NkTexNormalize(categoryRaw.CStr()).CStr());
					if (category < 0)
						return Not("genre de calque inconnu « ", categoryRaw.CStr(),
								   " ». Permis : couleur, matiere, image, motif, reglage.");
					float32 quantity = 0.3f, scale = 0.f, seed = -1.f;
					bool inverse = false, maps[NK_TEX_CHANNELS] = {true};
					NkVector<NkString> k2, v2;
					NkString overlay;
					for (usize i = 0; i < key.Size(); ++i) {
						const NkString k = NkTexNormalize(key[i].CStr());
						const int32 q = RankList("matiere|fichier|motif|filtre|masque|sur|dossier|sous", k.CStr());
						bool ok = true;
						if (q >= 0)
							said[q] = val[i];
						else if (Equals(k.CStr(), "quantite"))
							ok = Number("quantite", val[i], 0.01f, 1.f, quantity);
						else if (Equals(k.CStr(), "echelle"))
							ok = Number("echelle", val[i], 1.f, 256.f, scale);
						else if (Equals(k.CStr(), "graine"))
							ok = Number("graine", val[i], 0.f, 99999.f, seed);
						else if (Equals(k.CStr(), "inverse"))
							ok = Yes("inverse", val[i], inverse);
						else if (category == 3 && RankList("couleur|rugosite|metal|relief", k.CStr()) >= 0)
							overlay = overlay + NkString(" ") + k + NkString("=") + val[i];
						else if (category == 4 && Equals(k.CStr(), "canaux"))
							ok = Maps(val[i], maps);
						else {
							k2.PushBack(key[i]);
							v2.PushBack(val[i]);
						}
						if (!ok)
							return false;
					}
					const NkTexPreset *model = category == 1 ? NkTexFindPreset(said[MATIERE].CStr()) : nullptr;
					static const char *const kTitles[] = {"Couleur", "Matière", "Image",
														  "Motif",	 "Réglage", "Peinture"};
					title = TitleFree(!title.Empty() ? title : NkString(model ? model->title : kTitles[category]));
					NkTexLayer q;
					q.name = title;
					const NkString root = Free(title.CStr());
					if (category == 1) {
						if (!model) {
							Not(said[MATIERE].Empty() ? "quelle matiere ? « matiere=<un modele> »"
													  : "pas de matiere « ",
								said[MATIERE].CStr(), said[MATIERE].Empty() ? "" : " » dans les modeles");
							for (uint32 i = 0; i < NkTexPresetCount(); ++i)
								Not(i ? ", " : ". Permis : ", NkTexPresetAt(i).key);
							return Not(".");
						}
						if (!PlaceMaterial(q, model->key, root))
							return false;
					} else if (category == 2 || category == 5) {
						if (said[FILE].Empty())
							return Not("quelle image ? « fichier=\"C:/dossier/image.png\" ».");
						const NkNodeId im = New("image", root + NkString("_image"), title);
						if (!d.SetSetting(im, "fichier", said[FILE].CStr(), rep))
							return false;
						PlaceText(g, im, "role", NkString(category == 5 ? "peinture" : ""), "");
						q.channels[0].node = New("melange", root, title);
						Connect(g, q.channels[0].node, "dessus", Thread(im, "couleur"));
					} else if (category ==
							   3) { // le motif, sa quantité et ses nuances : la couche de l'assistant, telle quelle
						NkString l = NkString("couche ") + root + NkString(" motif=") +
									 (said[PATTERN].Empty() ? NkString("taches") : said[PATTERN]) +
									 NkString(" quantite=") + NkTexWriteNumber(quantity);
						l = l + (scale > 0.f ? NkString(" echelle=") + NkTexWriteNumber(scale) : NkString()) +
							(seed >= 0.f ? NkString(" graine=") + NkTexWriteNumber(seed) : NkString());
						l = l + (overlay.Empty() ? NkString(" couleur=#808080") : overlay);
						const uint32 before = g.RawNodeCount();
						const NkVector<NkTexLayer> below =
							c; // la couche se pose tout en haut : le reste de la pile n'a pas bougé
						if (!Apply(l))
							return false;
						GroupNes(before, title);
						Reload();
						const int32 lui = NkTexFindLayer(c, title.CStr());
						if (lui < 0 || c.Size() != below.Size() + 1)
							return Not("ce motif ne fait pas un calque.");
						q = c[(usize)lui];
						c = below;
					} else if (category == 4) {
						const NkTexKind *nat = NkTexFindKind(said[FILTER].Empty() ? "teinte" : said[FILTER].CStr());
						if (!nat || RankList(kFilters, nat->key) < 0)
							return Not(
								"reglage inconnu « ", said[FILTER].CStr(),
								" ». Permis : teinte, niveaux, flou, inverser, seuil, rampe, mosaique, transformer.");
						for (uint32 e = 0; e < NK_TEX_CHANNELS; ++e) {
							if (!maps[e])
								continue;
							const NkNodeId n =
								New(nat->key, root + NkString("_filtre") + NkString(kSuffixes[e]), title);
							Note(g, n, nat->inputs[0].name, e);
							q.channels[e].node = New("melange", root + NkString(kSuffixes[e]), title);
							Connect(g, q.channels[e].node, "dessus", Thread(n, nat->outputs[0].name));
						}
					} else {
						q.channels[0].node = New("melange", root, title);
						Connect(g, q.channels[0].node, "dessus", Gray(0.5f));
					}
					c.PushBack(q);
					for (usize k = 0; k < k2.Size(); ++k)
						if (!Adjust(c.Size() - 1, k2[k], v2[k]))
							return false;
					if (!said[FOLDER].Empty() && !Classify(title.CStr(), said[FOLDER].CStr()))
						return false;
					if ((!said[ABOVE].Empty() && !Reorder("sur", title.CStr(), said[ABOVE].CStr())) ||
						(!said[BELOW].Empty() && !Reorder("sous", title.CStr(), said[BELOW].CStr())))
						return false;
					if (said[MASK].Empty())
						return true;
					// il est dans la pile, à sa place : son masque peut lire ce qu'il y a dessous
					return Write() && Hide((usize)NkTexFindLayer(c, title.CStr()), said[MASK].CStr(), quantity, scale,
										   (int32)seed, inverse);
				}

				bool AdjustFolder(const NkVector<usize> &who, const NkString &key, const NkString &v) {
					const int32 k = RankList("opacite|visible", NkTexNormalize(key.CStr()).CStr());
					float32 x = 1.f;
					bool yes = true;
					if (k < 0)
						return Not("un dossier se regle par opacite et visible ; le reste appartient a ses calques.");
					if (k ? !Yes("visible", v, yes) : !Number("opacite", v, 0.f, 1.f, x))
						return false;
					for (usize q = 0; q < who.Size(); ++q)
						if (k)
							c[who[q]].folderVisible = yes;
						else
							c[who[q]].folderOpacity = x;
					return true;
				}

				bool Rename(const NkVector<usize> &who, bool folder, const char *old, const char *fresh) {
					const bool lui = NameOwn(old) == NameOwn(fresh); // seulement ses majuscules ou ses accents
					if (NameOwn(fresh).Empty() || (!lui && Taken(fresh)))
						return Not("« ", fresh, " » ne convient pas : nom vide, ou deja pris.");
					NkVector<NkNodeId> own;
					for (usize k = 0; k < who.Size(); ++k)
						if (folder)
							c[who[k]].folder = NkString(fresh);
						else
							Members(g, c[who[k]].name, [&](NkNodeId id) {
								// Retient les membres propres à cette couche.
								own.PushBack(id);
							});
					for (usize k = 0; k < own.Size(); ++k)
						Group(own[k], NkString(fresh));
					if (!folder)
						c[who[0]].name = NkString(fresh);
					return true;
				}
		};

		bool NkTexDocument::Push(const NkVector<NkString> &bare, const NkVector<NkString> &key,
								 const NkVector<NkString> &value, NkString &rep, bool &change) {
			const NkString what = bare.Size() ? NkTexNormalize(bare[0].CStr()) : NkString("lire");
			const char *a = bare.Size() > 1 ? bare[1].CStr() : "", *b = bare.Size() > 2 ? bare[2].CStr() : "";

			enum {
				READ,
				ADD,
				REGLER,
				MASK,
				ABOVE,
				BELOW,
				MONTER,
				DESCENDRE,
				FOLDER,
				DUPLIQUER,
				RENOMMER,
				REMOVE,
				SUPPRIMER
			};

			const int32 v = RankList(
				"lire|ajouter|regler|masque|sur|sous|monter|descendre|dossier|dupliquer|renommer|retirer|supprimer",
				what.CStr());
			if (v == READ) {
				NkTexStackText(*this, rep);
				return true;
			}
			NkTexStackEditor m(*this, rep);
			if (v < 0)
				return m.Not("« pile ", what.CStr(),
							 " » n'existe pas. Permis : lire, ajouter, regler, masque, sur, sous, monter, descendre, "
							 "dossier, dupliquer, renommer, retirer.");
			if (!a[0])
				return m.Not(v == ADD ? "forme attendue : pile ajouter couleur|matiere|image|motif|reglage \"Nom\" "
										"[reglage=valeur...]"
									  : "forme attendue : pile <verbe> \"Nom du calque\" ...");
			NkString name(a);
			const char *done = "range";
			bool ok = true;
			if (v == ADD) {
				name = NkString(b);
				done = "calque pose";
				ok = m.Add(bare[1], name, key, value);
			} else if (v == DUPLIQUER) {
				name = NkString(b);
				done = "copie";
				ok = m.Duplicate(a, name);
			} else if (v == REMOVE || v == SUPPRIMER) {
				done = "calque retire";
				ok = m.Remove(a);
			} else if (v == FOLDER)
				ok = m.Classify(a, b);
			else if (v >= ABOVE && v <= DESCENDRE)
				ok = m.Reorder(what.CStr(), a, b);
			else {
				NkVector<usize> who;
				bool folder = false;
				if (!m.Aim(a, who, &folder))
					return false;
				if (v == RENOMMER) {
					name = NkString(b);
					done = "renomme";
					ok = m.Rename(who, folder, a, b);
				} else if (v == REGLER) {
					done = "regle";
					if (!key.Size())
						return m.Not(
							"forme attendue : pile regler \"Nom\" opacite=0.5 visible=non mode=multiplier ...");
					for (usize i = 0; i < key.Size() && ok; ++i)
						ok = folder ? m.AdjustFolder(who, key[i], value[i]) : m.Adjust(who[0], key[i], value[i]);
				} else { // MASQUE
					bool inverse = false;
					float32 quantity = 0.3f, scale = 0.f, seed = -1.f;
					done = "masque de";
					if (folder || !b[0])
						return m.Not(
							folder ? "un dossier n'a pas de masque : masquer ses calques."
								   : "forme attendue : pile masque \"Nom\" "
									 "aretes|creux|relief|occlusion|taches|...|aucun [quantite= echelle= inverse=oui]");
					for (usize i = 0; i < key.Size() && ok; ++i) {
						const int32 k =
							RankList("quantite|echelle|graine|inverse", NkTexNormalize(key[i].CStr()).CStr());
						ok = k == 0	  ? m.Number("quantite", value[i], 0.01f, 1.f, quantity)
							 : k == 1 ? m.Number("echelle", value[i], 1.f, 256.f, scale)
							 : k == 2 ? m.Number("graine", value[i], 0.f, 99999.f, seed)
							 : k == 3 ? m.Yes("inverse", value[i], inverse)
									  : m.Not("un masque se regle par quantite, echelle, graine et inverse (recu « ",
											  key[i].CStr(), " »).");
					}
					ok = ok && m.Hide(who[0], b, quantity, scale, (int32)seed, inverse);
				}
			}
			if (!ok || (v < REMOVE && !m.Write())) // retirer a déjà refait les fils
				return false;
			ArrangeNew();
			rep = NkString(done) + NkString(" « ") + name + NkString(" »");
			return change = true;
		}

	} // namespace textures
} // namespace nkentseu
