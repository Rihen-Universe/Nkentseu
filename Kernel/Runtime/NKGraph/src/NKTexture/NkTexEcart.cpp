// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexEcart.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// L'ecart entre le document et la copie d'un canevas, en commandes (voir NkTexEcart.h).

#include "NKTexture/NkTexEcart.h"

namespace nkentseu {
	namespace textures {

		namespace {
			bool sSansCouper = false;

			struct Nom {
					graph::NkNodeId id;
					NkString nom;
			};
			bool Est(const NkString &a, const char *b) {
				return a == NkString(b);
			}
			NkString Cite(const NkString &v) {
				bool nu = !v.Empty();
				for (usize i = 0; i < v.Length(); ++i)
					nu = nu && v[i] != ' ' && v[i] != '"';
				if (nu)
					return v;
				NkString o("\"");
				for (usize i = 0; i < v.Length(); ++i)
					o.Append(v[i] == '"' ? '\'' : v[i]);
				o.Append('"');
				return o;
			}
			/// Une valeur comme une commande l'ecrit : un nombre, une couleur, ou un texte cite.
			NkString Valeur(const graph::NkGraphValue &v) {
				if (v.numbers.Size() >= 3)
					return NkTexEcrireCouleur(v.numbers.Data());
				return v.numbers.Size() ? NkTexEcrireNombre(v.numbers[0]) : Cite(v.text);
			}
			bool Pareille(const graph::NkGraphValue *a, const graph::NkGraphValue *b) {
				const bool pa = a && a->IsSet(), pb = b && b->IsSet();
				return pa == pb && (!pa || Valeur(*a) == Valeur(*b));
			}
			/// « noeud.prise » dans la copie, avec les noms que le document connaitra.
			NkString Prise(const graph::NkNodeGraph &g, const NkVector<Nom> &noms, graph::NkNodeId n, int32 prise) {
				const graph::NkNode *q = g.Find(n);
				NkString o;
				for (usize i = 0; i < noms.Size(); ++i)
					if (noms[i].id == n)
						o = noms[i].nom;
				if (!q || prise < 0 || (usize)prise >= q->sockets.Size())
					return o;
				return o + NkString(".") + q->sockets[(usize)prise].name;
			}
		} // namespace

		void NkTexMutationEcart(bool actif) {
			sSansCouper = actif;
		}

		void NkTexEcart(const NkTexDocument &doc, const graph::NkNodeGraph &copie, NkVector<NkString> &out) {
			out.Clear();
			const graph::NkNodeGraph &g = doc.Graphe();
			auto Connu = [&](const graph::NkNode *c) { // le meme noeud, et non un neuf qui a repris son identite
				const graph::NkNode *d = c ? g.Find(c->id) : nullptr;
				return d && d->alive && d->type == c->type ? d : nullptr;
			};

			// ── 1. Les noeuds partis (avec leurs fils : la touche Suppr ne recoud pas) ──
			for (uint32 i = 0; i < g.RawNodeCount(); ++i) {
				const graph::NkNode *d = g.RawNodeAt(i);
				if (!d || !d->alive || Est(d->type, "sortie"))
					continue;
				const graph::NkNode *c = copie.Find(d->id);
				if (!c || !c->alive || !(c->type == d->type))
					out.PushBack(NkString("retirer ") + d->label + NkString(" net=oui"));
			}

			// ── 2. Les noms : ceux du document, puis un nom libre pour chaque neuf ──
			NkVector<Nom> noms;
			for (uint32 i = 0; i < copie.RawNodeCount(); ++i)
				if (const graph::NkNode *c = copie.RawNodeAt(i); c && c->alive)
					if (const graph::NkNode *d = Connu(c)) {
						Nom n;
						n.id = c->id;
						n.nom = d->label;
						noms.PushBack(n);
					}
			auto Pris = [&](const NkString &n) {
				for (usize k = 0; k < noms.Size(); ++k)
					if (noms[k].nom == n)
						return true;
				return n.Empty() || Est(n, "sortie");
			};
			for (uint32 i = 0; i < copie.RawNodeCount(); ++i) {
				const graph::NkNode *c = copie.RawNodeAt(i);
				if (!c || !c->alive || Connu(c) || Est(c->type, "sortie") || !NkTexTrouveNature(c->type.CStr()))
					continue;
				NkString voulu, libre; // lettres, chiffres, soulignes : ce qu'« ajouter » en ferait
				const NkString dit = NkTexNormalise(c->label.CStr());
				for (usize k = 0; k < dit.Length(); ++k)
					voulu.Append(((dit[k] >= 'a' && dit[k] <= 'z') || (dit[k] >= '0' && dit[k] <= '9')) ? dit[k] : '_');
				libre = voulu.Empty() ? c->type : voulu;
				for (int32 k = 2; Pris(libre); ++k)
					libre = (voulu.Empty() ? c->type : voulu) + NkTexEcrireNombre((float32)k);
				Nom n;
				n.id = c->id;
				n.nom = libre;
				noms.PushBack(n);
				out.PushBack(NkString("ajouter ") + c->type + NkString(" ") + libre);
			}

			// ── 3. Le nom, la place, les reglages, les constantes ────────────────────
			for (usize i = 0; i < noms.Size(); ++i) {
				const graph::NkNode *c = copie.Find(noms[i].id), *d = Connu(c);
				const NkTexNature *nat = NkTexTrouveNature(c->type.CStr());
				if (!d || d->x != c->x || d->y != c->y)
					out.PushBack(NkString("placer ") + noms[i].nom + NkString(" ") + NkTexEcrireNombre(c->x) + NkString(" ") + NkTexEcrireNombre(c->y));
				NkString regle;
				for (uint32 k = 0; nat && k < nat->nReglages; ++k) {
					const graph::NkGraphValue *a = d ? g.FindProp(d->id, nat->reglages[k].nom) : nullptr, *b = copie.FindProp(c->id, nat->reglages[k].nom);
					if (!b || !b->IsSet() || Pareille(a, b))
						continue;
					regle = regle + NkString(" ") + NkString(nat->reglages[k].nom) + NkString("=") + Valeur(*b);
				}
				for (uint32 k = 0; nat && k < nat->nEntrees; ++k) {
					const char *e = nat->entrees[k].nom;
					const graph::NkGraphValue *a = d ? g.SocketDefault(d->id, e, graph::NkSocketDir::Input) : nullptr, *b = copie.SocketDefault(c->id, e, graph::NkSocketDir::Input);
					if (!b || !b->IsSet() || Pareille(a, b))
						continue;
					regle = regle + NkString(" ") + NkString(e) + NkString("=") + Valeur(*b);
				}
				if (!regle.Empty())
					out.PushBack(NkString("regler ") + noms[i].nom + regle);
			}

			// ── 4. Les fils : couper, puis relier ────────────────────────────────────
			for (usize i = 0; i < noms.Size(); ++i) {
				const graph::NkNode *c = copie.Find(noms[i].id), *d = Connu(c);
				for (usize k = 0; k < c->sockets.Size(); ++k) {
					if (c->sockets[k].dir != graph::NkSocketDir::Input)
						continue;
					const graph::NkLink *b = copie.IncomingOf(c->id, (int32)k);
					const graph::NkLink *a = d ? g.IncomingOf(d->id, d->FindSocket(c->sockets[k].name.CStr(), graph::NkSocketDir::Input)) : nullptr;
					const NkString vers = Prise(copie, noms, c->id, (int32)k);
					if (a && !b) {
						// un fil dont la source est partie est deja coupe par « retirer »
						const graph::NkNode *s = copie.Find(a->fromNode);
						if (s && s->alive && !sSansCouper)
							out.PushBack(NkString("delier ") + vers);
					} else if (b && (!a || a->fromNode != b->fromNode || a->fromSocket != b->fromSocket || !Connu(copie.Find(b->fromNode))))
						out.PushBack(NkString("relier ") + Prise(copie, noms, b->fromNode, b->fromSocket) + NkString(" -> ") + vers);
				}
			}
		}

		bool NkTexJouerEcart(NkTexDocument &doc, const graph::NkNodeGraph &copie, NkString &rendu) {
			rendu = NkString();
			NkVector<NkString> l;
			NkTexEcart(doc, copie, l);
			if (!l.Size())
				return false;
			NkString t;
			for (usize i = 0; i < l.Size(); ++i) {
				t.Append(l[i]);
				t.Append('\n');
			}
			return doc.ExecuterTexte(t.CStr(), rendu, true) == 0;
		}

	} // namespace textures
} // namespace nkentseu
