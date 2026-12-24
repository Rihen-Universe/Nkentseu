// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Applications/NkTexGrapheBanc/src/ecart_cas.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// LA COPIE DU CANEVAS ET LE DOCUMENT (NkTexEcart) : ce qu'une souris fait a la copie doit arriver
// au document, en commandes et en UN cran d'annulation. La comparaison ne se sert pas du code
// eprouve : chaque graphe est reduit a une SIGNATURE (nature, place, reglages, fils) triee.

#include "ia.h"

#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h"
#include "NKTexture/NkTexEcart.h"

using namespace nkentseu;
using namespace nkentseu::textures;

namespace {
	uint32 sCas = 0, sRouges = 0;

	void Verifie(bool ok, const char *nom, const char *detail = "") {
		++sCas;
		sRouges += ok ? 0u : 1u;
		if (ok)
			return;
		const char *const t[] = {"ROUGE ", nom, " : ", detail, "\n"};
		for (const char *x : t)
			NkFputs(x, NkStdStream::NK_StdStream_Output);
	}
	bool Avant(const NkString &a, const NkString &b) {
		const usize n = a.Length() < b.Length() ? a.Length() : b.Length();
		for (usize i = 0; i < n; ++i)
			if (a[i] != b[i])
				return (uint8)a[i] < (uint8)b[i];
		return a.Length() < b.Length();
	}
	NkString Repere(const graph::NkNode &n) {
		char b[160];
		NkSnprintf(b, sizeof(b), "%s@%.1f,%.1f", n.type.CStr(), (double)n.x, (double)n.y);
		return NkString(b);
	}
	NkString Dite(const graph::NkGraphValue *v) {
		NkString o;
		if (!v || !v->IsSet())
			return NkString("-");
		for (usize i = 0; i < v->numbers.Size(); ++i) {
			char b[32];
			NkSnprintf(b, sizeof(b), "%.3f/", (double)v->numbers[i]);
			o.Append(b);
		}
		o.Append(v->numbers.Size() ? "" : v->text.CStr());
		return o;
	}
	/// Le graphe, sans aucun nom ni identite.
	NkString Signature(const graph::NkNodeGraph &g) {
		NkVector<NkString> l;
		for (uint32 i = 0; i < g.RawNodeCount(); ++i) {
			const graph::NkNode *n = g.RawNodeAt(i);
			if (!n || !n->alive)
				continue;
			NkString s = Repere(*n);
			const NkTexNature *nat = NkTexTrouveNature(n->type.CStr());
			for (uint32 k = 0; nat && k < nat->nReglages; ++k) {
				s.Append(" ");
				s.Append(nat->reglages[k].nom);
				s.Append("=");
				s.Append(Dite(g.FindProp(n->id, nat->reglages[k].nom)));
			}
			for (usize k = 0; k < n->sockets.Size(); ++k)
				if (n->sockets[k].dir == graph::NkSocketDir::Input) {
					s.Append(" ");
					s.Append(n->sockets[k].name);
					s.Append(":");
					s.Append(Dite(g.SocketDefault(n->id, n->sockets[k].name.CStr(), graph::NkSocketDir::Input)));
					if (const graph::NkLink *f = g.IncomingOf(n->id, (int32)k))
						if (const graph::NkNode *d = g.Find(f->fromNode)) {
							s.Append("<-");
							s.Append(Repere(*d));
							s.Append(".");
							s.Append(d->sockets[(usize)f->fromSocket].name);
						}
				}
			l.PushBack(s);
		}
		for (usize i = 1; i < l.Size(); ++i)
			for (usize k = i; k > 0 && Avant(l[k], l[k - 1]); --k) {
				const NkString t = l[k];
				l[k] = l[k - 1];
				l[k - 1] = t;
			}
		NkString o;
		for (usize i = 0; i < l.Size(); ++i) {
			o.Append(l[i]);
			o.Append("\n");
		}
		return o;
	}
	NkString Texte(const NkTexDocument &d) {
		NkString t;
		d.Ecrire(t, true);
		return t;
	}
	/// Joue la copie, et veut : le document EST la copie, en un cran, et « annuler » rend l'avant.
	void Joue(NkTexDocument &d, const graph::NkNodeGraph &copie, const char *nom) {
		const NkString avant = Texte(d);
		const uint32 crans = d.NbAnnuler();
		NkString r;
		const bool ok = NkTexJouerEcart(d, copie, r);
		Verifie(ok && Signature(d.Graphe()) == Signature(copie), nom, r.Empty() ? "le document n'est pas la copie" : r.CStr());
		Verifie(d.NbAnnuler() == crans + 1, "un seul cran d'annulation", nom);
		d.Annuler();
		Verifie(Texte(d) == avant, "annuler rend le document d'avant", nom);
		d.Retablir();
		Verifie(Signature(d.Graphe()) == Signature(copie), "retablir rend la copie", nom);
	}
	graph::NkNodeId Premier(const graph::NkNodeGraph &g, uint32 rang) {
		for (uint32 i = 0; i < g.RawNodeCount(); ++i)
			if (const graph::NkNode *n = g.RawNodeAt(i); n && n->alive && !(n->type == NkString("sortie")) && rang-- == 0)
				return n->id;
		return graph::NK_NODE_INVALID;
	}
} // namespace

unsigned BancEcart(unsigned *cas) {
	// ── 1. Les modeles : le meme scenario sur chacun ─────────────────────────
	for (uint32 m = 0; m < NkTexModeleCount(); ++m) {
		const char *cle = NkTexModeleAt(m).cle;
		NkTexDocument d;
		NkString r;
		d.Executer((NkString("modele ") + NkString(cle)).CStr(), r);
		graph::NkNodeGraph c = d.Graphe();
		NkVector<NkString> l;
		NkTexEcart(d, c, l);
		Verifie(l.Size() == 0 && !NkTexJouerEcart(d, c, r) && r.Empty(), "une copie intacte n'ecrit rien", l.Size() ? l[0].CStr() : cle);
		uint32 vivants = c.NodeCount();
		// bouger, regler une constante, couper un fil
		const graph::NkNodeId a = Premier(c, 0);
		c.Find(a)->x += 37.f;
		c.Find(a)->y -= 12.f;
		if (c.LinkCount())
			c.Disconnect(c.LinkAt(c.LinkCount() / 2)->id);
		Joue(d, c, cle);
		// retirer un noeud du milieu, avec ses fils
		c = d.Graphe();
		c.RemoveNode(Premier(c, vivants / 2));
		Joue(d, c, cle);
	}

	// ── 2. Un noeud neuf, dont le nom est pris, relie des deux cotes ─────────
	{
		NkTexDocument d, v;
		NkString r;
		const char *base = "ajouter bruit veines\najouter rampe teinte\nrelier veines -> teinte\nrelier teinte -> sortie.couleur\nplacer veines 0 0\nplacer teinte 300 0\nplacer sortie 700 0";
		Verifie(d.ExecuterTexte(base, r, true) == 0, "document de depart", r.CStr());
		v.ExecuterTexte(base, r, true);
		v.ExecuterTexte("ajouter melange neuf\nplacer neuf 500 40\nregler neuf dessus=#204060\nrelier teinte -> neuf.fond\nrelier neuf -> sortie.couleur", r, true);
		Verifie(v.Trouve("neuf") != graph::NK_NODE_INVALID, "le document temoin", r.CStr());
		// la meme chose a la souris : la copie recoit un noeud cree comme le document les cree
		graph::NkNodeGraph c = v.Graphe();
		for (uint32 i = 0; i < c.RawNodeCount(); ++i)
			if (const graph::NkNode *n = c.RawNodeAt(i); n && n->alive && n->label == NkString("neuf"))
				c.Find(n->id)->label = NkString("veines"); // un nom deja pris
		NkVector<NkString> l;
		NkTexEcart(d, c, l);
		bool renomme = false;
		for (usize i = 0; i < l.Size(); ++i)
			renomme = renomme || l[i] == NkString("ajouter melange veines2");
		Verifie(renomme, "un nom pris en recoit un libre", l.Size() ? l[0].CStr() : "rien");
		Joue(d, c, "noeud neuf relie");
		NkTexCartes x, y;
		d.Calculer(32, x, &r);
		v.Calculer(32, y, &r);
		bool meme = x.couleur.px.Size() == y.couleur.px.Size() && x.couleur.px.Size() > 0;
		for (usize i = 0; meme && i < x.couleur.px.Size(); ++i)
			meme = x.couleur.px[i] == y.couleur.px[i];
		Verifie(meme, "l'image est celle des memes commandes");
	}

	// ── 3. Supprimer le noeud d'une couche ne supprime pas la couche ─────────
	{
		NkTexDocument d;
		NkString r;
		d.ExecuterTexte("modele beton\ncouche rouille couleur=#8a4520 quantite=0.3", r, true);
		graph::NkNodeGraph c = d.Graphe();
		const graph::NkNodeId n = d.Trouve("rouille");
		Verifie(n != graph::NK_NODE_INVALID, "la couche « rouille » a un noeud de ce nom", r.CStr());
		c.RemoveNode(n);
		Joue(d, c, "un seul noeud de la couche");
	}

	// ── 4. Une copie impossible est refusee, et le document n'a pas bouge ────
	{
		NkTexDocument d;
		NkString r;
		d.ExecuterTexte("ajouter bruit a\nrelier a -> sortie.hauteur", r, true);
		graph::NkNodeGraph c = d.Graphe();
		graph::NkGraphValue v;
		v.type = c.Find(Premier(c, 0))->sockets[0].type; // une valeur sans type serait « jamais renseignee »
		v.text = NkString("pas_une_valeur");
		c.SetProp(Premier(c, 0), NkTexTrouveNature("bruit")->reglages[0].nom, v);
		c.Find(Premier(c, 0))->x += 10.f;
		const NkString avant = Texte(d);
		Verifie(!NkTexJouerEcart(d, c, r) && !r.Empty() && Texte(d) == avant, "une valeur refusee laisse le document intact", r.CStr());
	}
	if (cas)
		*cas = sCas;
	return sRouges;
}
