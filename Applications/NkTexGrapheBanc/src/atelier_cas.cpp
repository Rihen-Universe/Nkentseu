// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Applications/NkTexGrapheBanc/src/atelier_cas.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// L'ATELIER SANS SON ECRAN (NkTexAtelier) : ce que les boutons, les curseurs, le canevas, le
// fichier et la phrase font a la matiere, et les images calculees sur l'autre fil.

#include "ia.h"

#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkSortie.h"
#include "NKTexture/NkTexAtelier.h"
#include "NKTime/NkChrono.h"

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
	NkString Texte(const NkTexAtelier &a) {
		NkString t;
		a.doc.Ecrire(t);
		return t;
	}
	/// Attend le prochain rendu de la fabrique (30 s au plus : le banc rougit, il ne pend pas).
	bool Attendre(NkTexFabrique &f, NkTexRendu &r) {
		NkChrono t;
		while (t.Elapsed().ToMilliseconds() < 30000.0) {
			if (f.Recevoir(r))
				return true;
			NkChrono::Sleep((int64)2);
		}
		return false;
	}
	bool Pareils(const NkTexPixels &a, const NkTexPixels &b) {
		bool ok = a.w == b.w && a.h == b.h && a.px.Size() == b.px.Size() && a.px.Size() > 0;
		for (usize i = 0; ok && i < a.px.Size(); ++i)
			ok = a.px[i] == b.px[i];
		return ok;
	}
} // namespace

unsigned BancAtelier(unsigned *cas) {
	char b[200];
	// ── 1. Choisir, colorer, annuler ─────────────────────────────────────────
	for (uint32 m = 0; m < NkTexModeleCount(); ++m) {
		NkTexAtelier a;
		const char *cle = NkTexModeleAt(m).cle;
		Verifie(a.Choisir(cle) && a.ouvert && !a.refus && !a.AEnregistrer(), "choisir un modele", cle);
		NkVector<NkTexArret> c;
		const uint32 n = a.Couleurs(c);
		Verifie(n >= 1, "la matiere a des couleurs a regler", cle);
		const float32 rouge[3] = {0.8f, 0.02f, 0.02f};
		const NkString avant = Texte(a);
		Verifie(n == 0 || a.PoserCouleur(n - 1, rouge), "poser une couleur", a.message.CStr());
		a.Couleurs(c);
		Verifie(n == 0 || (c.Size() == n && c[n - 1].c[0] > 0.78f && c[n - 1].c[1] < 0.03f), "la couleur posee est celle qu'on relit", cle);
		Verifie(a.AEnregistrer(), "une couleur changee est a enregistrer", cle);
		a.Annuler();
		Verifie(Texte(a) == avant, "annuler rend la couleur", cle);
	}
	{
		NkTexAtelier a;
		Verifie(!a.Choisir("zorglub") && !a.ouvert && a.refus && !a.message.Empty(), "un modele inconnu est refuse et dit");
		a.Vierge();
		NkVector<NkTexArret> c;
		Verifie(a.ouvert && a.Couleurs(c) == 1 && a.toile.NodeCount() == 2, "la matiere vierge : une couleur et la sortie");
	}

	// ── 2. Un curseur glisse : UN cran ───────────────────────────────────────
	{
		NkTexAtelier a;
		a.Choisir("bois");
		const uint32 crans = a.doc.NbAnnuler();
		const NkString avant = Texte(a);
		graph::NkNodeId bruit = graph::NK_NODE_INVALID;
		for (uint32 i = 0; i < a.toile.RawNodeCount(); ++i)
			if (const graph::NkNode *n = a.toile.RawNodeAt(i); n && n->alive && n->type == NkString("bruit"))
				bruit = n->id;
		a.Saisir();
		for (int32 i = 2; i < 32; ++i) {
			NkSnprintf(b, sizeof(b), "%d", i);
			a.Regler(bruit, "echelle_x", b);
		}
		a.Lacher();
		NkSnprintf(b, sizeof(b), "%u crans", a.doc.NbAnnuler() - crans);
		Verifie(a.doc.NbAnnuler() == crans + 1, "un curseur glisse est UN cran d'annulation", b);
		a.Annuler();
		Verifie(Texte(a) == avant, "et il s'annule d'un coup");
	}

	// ── 3. Le canevas ────────────────────────────────────────────────────────
	{
		NkTexAtelier a;
		a.Choisir("briques");
		graph::NkNodeId n = graph::NK_NODE_INVALID;
		for (uint32 i = 0; i < a.toile.RawNodeCount() && n == graph::NK_NODE_INVALID; ++i)
			if (const graph::NkNode *q = a.toile.RawNodeAt(i); q && q->alive)
				n = q->id;
		a.toile.Find(n)->x += 55.f;
		Verifie(a.JouerToile() && a.doc.Graphe().Find(n)->x == a.toile.Find(n)->x, "un noeud bouge sur la toile bouge dans le document", a.message.CStr());
		graph::NkGraphValue v;
		v.type = a.toile.Find(n)->sockets[0].type;
		v.text = NkString("pas_une_valeur");
		const NkTexNature *nat = NkTexTrouveNature(a.toile.Find(n)->type.CStr());
		a.toile.SetProp(n, nat->reglages[0].nom, v);
		const NkString avant = Texte(a);
		const bool ok = a.JouerToile();
		const graph::NkGraphValue *w = a.toile.FindProp(n, nat->reglages[0].nom);
		Verifie(!ok && a.refus && !a.message.Empty() && Texte(a) == avant && (!w || !(w->text == NkString("pas_une_valeur"))), "un geste refuse est dit, et la toile redevient le document", a.message.CStr());
	}

	// ── 4. Le fichier ────────────────────────────────────────────────────────
	{
		const char *F = "Build/banc_atelier.nktexg";
		NkTexAtelier a, o;
		a.Choisir("bois");
		a.Jouer("variante taille=0.5");
		Verifie(a.AEnregistrer(), "modifiee : a enregistrer");
		Verifie(a.Enregistrer(F) && !a.AEnregistrer(), "enregistree", a.message.CStr());
		Verifie(o.Ouvrir(F) && Texte(o) == Texte(a) && o.ouvert && !o.AEnregistrer(), "rouverte a l'identique", o.message.CStr());
		Verifie(!o.Ouvrir("Build/nexiste_pas.nktexg") && o.refus && Texte(o) == Texte(a), "un fichier absent est dit, la matiere reste");
		Verifie(!a.Enregistrer("Z:/nulle/part/x.nktexg") && a.refus, "un chemin impossible est dit");
	}

	// ── 5. La phrase, sans modele de langage ─────────────────────────────────
	{
		NkTexAtelier a;
		a.Demander("un sol en marbre blanc");
		Verifie(a.EnAttente() && a.Session().Messages().Size() >= 2, "la demande attend une reponse");
		Verifie(a.SansModele() && a.ouvert && !a.EnAttente() && !a.message.Empty() && a.toile.NodeCount() > 2, "marbre blanc, sans modele", a.message.CStr());
		const uint32 crans = a.doc.NbAnnuler();
		a.Demander("plus sombre et un peu de mousse");
		Verifie(a.SansModele() && a.doc.NbAnnuler() == crans + 1, "une retouche est un cran", a.message.CStr());
		const NkString avant = Texte(a);
		a.Demander("zblorg krafuti");
		Verifie(!a.SansModele() && a.refus && !a.message.Empty() && Texte(a) == avant, "rien compris : c'est dit, et rien ne bouge", a.message.CStr());
	}

	// ── 6. La fabrique ───────────────────────────────────────────────────────
	{
		NkTexAtelier a;
		a.Choisir("briques");
		NkTexFabrique f;
		f.tailleFine = 128;
		f.Demander(a.doc);
		NkTexRendu r;
		Verifie(Attendre(f, r) && r.esquisse && r.version == a.doc.Version() && r.erreur.Empty(), "l'esquisse d'abord", r.erreur.CStr());
		NkSnprintf(b, sizeof(b), "%u vignettes, %u noeuds", (uint32)r.vignettes.Size(), a.toile.NodeCount());
		Verifie(r.vignettes.Size() == a.toile.NodeCount(), "une vignette par noeud", b);
		Verifie(Attendre(f, r) && !r.esquisse && r.version == a.doc.Version(), "le rendu fin ensuite");
		NkTexCartes c;
		NkTexPixels p;
		a.doc.Calculer(128, c);
		p.De(c.couleur, true);
		Verifie(Pareils(p, r.plat), "la meme image que le calcul direct");
		Verifie(r.repete.w == 510 && r.objet.w == 400, "repetee, et sur un objet");
		// dix reglages de suite : le dernier rendu est celui de la derniere version
		for (int32 i = 0; i < 10; ++i) {
			a.Jouer(i & 1 ? "variante taille=2" : "variante relief=0.5");
			f.Demander(a.doc);
		}
		uint32 recus = 0;
		while (Attendre(f, r)) {
			++recus;
			if (!r.esquisse && r.version == a.doc.Version())
				break;
		}
		NkSnprintf(b, sizeof(b), "%u rendus, version %u sur %u", recus, r.version, a.doc.Version());
		Verifie(r.version == a.doc.Version() && !r.esquisse && recus <= 20, "le dernier rendu est la derniere version", b);
		// la bibliotheque
		f.Bibliotheque(48);
		uint32 recu = 0, pleins = 0, i = 0;
		NkChrono t;
		while (recu < NkTexModeleCount() && t.Elapsed().ToMilliseconds() < 120000.0) {
			if (!f.RecevoirModele(i, p)) {
				NkChrono::Sleep((int64)2);
				continue;
			}
			recu += i == recu ? 1u : 0u;
			pleins += p.w == 48 && p.px.Size() == 48u * 48u * 4u ? 1u : 0u;
		}
		NkSnprintf(b, sizeof(b), "%u recues, %u pleines, %.0f ms", recu, pleins, t.Elapsed().ToMilliseconds());
		Verifie(recu == NkTexModeleCount() && pleins == recu, "une vignette par modele", b);
	}
	if (cas)
		*cas = sCas;
	return sRouges;
}
