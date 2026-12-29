// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexDiff.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// L'ecart entre le document et la copie d'un canevas, en commandes (voir NkTexDiff.h).

#include "NKTexture/NkTexDiff.h"

namespace nkentseu {
	namespace textures {

		namespace {
			bool sWithoutCut = false;

			struct Name {
					graph::NkNodeId id;
					NkString name;
			};

			bool Equals(const NkString &a, const char *b) {
				return a == NkString(b);
			}

			NkString Cited(const NkString &v) {
				bool bare = !v.Empty();
				for (usize i = 0; i < v.Length(); ++i)
					bare = bare && v[i] != ' ' && v[i] != '"';
				if (bare)
					return v;
				NkString o("\"");
				for (usize i = 0; i < v.Length(); ++i)
					o.Append(v[i] == '"' ? '\'' : v[i]);
				o.Append('"');
				return o;
			}

			/// Une valeur comme une commande l'ecrit : un nombre, une couleur, ou un texte cite.
			NkString Value(const graph::NkGraphValue &v) {
				if (v.numbers.Size() >= 3)
					return NkTexWriteColor(v.numbers.Data());
				return v.numbers.Size() ? NkTexWriteNumber(v.numbers[0]) : Cited(v.text);
			}

			bool Same(const graph::NkGraphValue *a, const graph::NkGraphValue *b) {
				const bool pa = a && a->IsSet(), pb = b && b->IsSet();
				return pa == pb && (!pa || Value(*a) == Value(*b));
			}

			/// « noeud.prise » dans la copie, avec les noms que le document connaitra.
			NkString Socket(const graph::NkNodeGraph &g, const NkVector<Name> &names, graph::NkNodeId n, int32 socket) {
				const graph::NkNode *q = g.Find(n);
				NkString o;
				for (usize i = 0; i < names.Size(); ++i)
					if (names[i].id == n)
						o = names[i].name;
				if (!q || socket < 0 || (usize)socket >= q->sockets.Size())
					return o;
				return o + NkString(".") + q->sockets[(usize)socket].name;
			}
		} // namespace

		void NkTexMutationDiff(bool active) {
			sWithoutCut = active;
		}

		void NkTexDiff(const NkTexDocument &doc, const graph::NkNodeGraph &copy, NkVector<NkString> &out) {
			out.Clear();
			const graph::NkNodeGraph &g = doc.Graph();
			auto Known = [&](const graph::NkNode *c) { // le meme noeud, et non un neuf qui a repris son identite
				const graph::NkNode *d = c ? g.Find(c->id) : nullptr;
				return d && d->alive && d->type == c->type ? d : nullptr;
			};

			// ── 1. Les noeuds partis (avec leurs fils : la touche Suppr ne recoud pas) ──
			for (uint32 i = 0; i < g.RawNodeCount(); ++i) {
				const graph::NkNode *d = g.RawNodeAt(i);
				if (!d || !d->alive || Equals(d->type, "sortie"))
					continue;
				const graph::NkNode *c = copy.Find(d->id);
				if (!c || !c->alive || !(c->type == d->type))
					out.PushBack(NkString("retirer ") + d->label + NkString(" net=oui"));
			}

			// ── 2. Les noms : ceux du document, puis un nom libre pour chaque neuf ──
			NkVector<Name> names;
			for (uint32 i = 0; i < copy.RawNodeCount(); ++i)
				if (const graph::NkNode *c = copy.RawNodeAt(i); c && c->alive)
					if (const graph::NkNode *d = Known(c)) {
						Name n;
						n.id = c->id;
						n.name = d->label;
						names.PushBack(n);
					}
			auto Taken = [&](const NkString &n) {
				for (usize k = 0; k < names.Size(); ++k)
					if (names[k].name == n)
						return true;
				return n.Empty() || Equals(n, "sortie");
			};
			for (uint32 i = 0; i < copy.RawNodeCount(); ++i) {
				const graph::NkNode *c = copy.RawNodeAt(i);
				if (!c || !c->alive || Known(c) || Equals(c->type, "sortie") || !NkTexFindKind(c->type.CStr()))
					continue;
				NkString wanted, free; // lettres, chiffres, soulignes : ce qu'« ajouter » en ferait
				const NkString said = NkTexNormalize(c->label.CStr());
				for (usize k = 0; k < said.Length(); ++k)
					wanted.Append(((said[k] >= 'a' && said[k] <= 'z') || (said[k] >= '0' && said[k] <= '9')) ? said[k]
																											 : '_');
				free = wanted.Empty() ? c->type : wanted;
				for (int32 k = 2; Taken(free); ++k)
					free = (wanted.Empty() ? c->type : wanted) + NkTexWriteNumber((float32)k);
				Name n;
				n.id = c->id;
				n.name = free;
				names.PushBack(n);
				out.PushBack(NkString("ajouter ") + c->type + NkString(" ") + free);
			}

			// ── 3. Le nom, la place, les reglages, les constantes ────────────────────
			for (usize i = 0; i < names.Size(); ++i) {
				const graph::NkNode *c = copy.Find(names[i].id), *d = Known(c);
				const NkTexKind *nat = NkTexFindKind(c->type.CStr());
				if (!d || d->x != c->x || d->y != c->y)
					out.PushBack(NkString("placer ") + names[i].name + NkString(" ") + NkTexWriteNumber(c->x) +
								 NkString(" ") + NkTexWriteNumber(c->y));
				NkString rule;
				for (uint32 k = 0; nat && k < nat->nSettings; ++k) {
					const graph::NkGraphValue *a = d ? g.FindProp(d->id, nat->settings[k].name) : nullptr,
											  *b = copy.FindProp(c->id, nat->settings[k].name);
					if (!b || !b->IsSet() || Same(a, b))
						continue;
					rule = rule + NkString(" ") + NkString(nat->settings[k].name) + NkString("=") + Value(*b);
				}
				for (uint32 k = 0; nat && k < nat->nInputs; ++k) {
					const char *e = nat->inputs[k].name;
					const graph::NkGraphValue *a = d ? g.SocketDefault(d->id, e, graph::NkSocketDir::NK_SocketDir_Input)
													 : nullptr,
											  *b = copy.SocketDefault(c->id, e, graph::NkSocketDir::NK_SocketDir_Input);
					if (!b || !b->IsSet() || Same(a, b))
						continue;
					rule = rule + NkString(" ") + NkString(e) + NkString("=") + Value(*b);
				}
				if (!rule.Empty())
					out.PushBack(NkString("regler ") + names[i].name + rule);
			}

			// ── 4. Les fils : couper, puis relier ────────────────────────────────────
			for (usize i = 0; i < names.Size(); ++i) {
				const graph::NkNode *c = copy.Find(names[i].id), *d = Known(c);
				for (usize k = 0; k < c->sockets.Size(); ++k) {
					if (c->sockets[k].dir != graph::NkSocketDir::NK_SocketDir_Input)
						continue;
					const graph::NkLink *b = copy.IncomingOf(c->id, (int32)k);
					const graph::NkLink *a =
						d ? g.IncomingOf(
								d->id, d->FindSocket(c->sockets[k].name.CStr(), graph::NkSocketDir::NK_SocketDir_Input))
						  : nullptr;
					const NkString to = Socket(copy, names, c->id, (int32)k);
					if (a && !b) {
						// un fil dont la source est partie est deja coupe par « retirer »
						const graph::NkNode *s = copy.Find(a->fromNode);
						if (s && s->alive && !sWithoutCut)
							out.PushBack(NkString("delier ") + to);
					} else if (b && (!a || a->fromNode != b->fromNode || a->fromSocket != b->fromSocket ||
									 !Known(copy.Find(b->fromNode))))
						out.PushBack(NkString("relier ") + Socket(copy, names, b->fromNode, b->fromSocket) +
									 NkString(" -> ") + to);
				}
			}
		}

		bool NkTexApplyDiff(NkTexDocument &doc, const graph::NkNodeGraph &copy, NkString &render) {
			render = NkString();
			NkVector<NkString> l;
			NkTexDiff(doc, copy, l);
			if (!l.Size())
				return false;
			NkString t;
			for (usize i = 0; i < l.Size(); ++i) {
				t.Append(l[i]);
				t.Append('\n');
			}
			return doc.ExecuteText(t.CStr(), render, true) == 0;
		}

	} // namespace textures
} // namespace nkentseu
