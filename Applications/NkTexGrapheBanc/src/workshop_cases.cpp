/**
 * @file workshop_cases.cpp
 * @brief @File    Applications/NkTexGrapheBanc/src/workshop_cases.cpp
 * @details L'ATELIER SANS SON ECRAN (NkTexWorkshop) : ce que les boutons, les curseurs, le canevas, le
 *          fichier et la phrase font a la matiere, et les images calculees sur l'autre fil.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "ai.h"

#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h"
#include "NKTexture/NkTexWorkshop.h"
#include "NKTime/NkChrono.h"

using namespace nkentseu;
using namespace nkentseu::textures;

namespace {
	uint32 sCase = 0, sRed = 0;

	void Verified(bool ok, const char *name, const char *detail = "") {
		++sCase;
		sRed += ok ? 0u : 1u;
		if (ok)
			return;
		const char *const t[] = {"ROUGE ", name, " : ", detail, "\n"};
		for (const char *x : t)
			NkFputs(x, NkStdStream::NK_StdStream_Output);
	}

	NkString Text(const NkTexWorkshop &a) {
		NkString t;
		a.doc.Write(t);
		return t;
	}

	/// Attend le prochain rendu de la fabrique (30 s au plus : le banc rougit, il ne pend pas).
	bool Attendre(NkTexRenderWorker &f, NkTexRenderResult &r) {
		NkChrono t;
		while (t.Elapsed().ToMilliseconds() < 30000.0) {
			if (f.Receive(r))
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

unsigned BenchWorkshop(unsigned *cas) {
	char b[200];
	// ── 1. Choisir, colorer, annuler ─────────────────────────────────────────
	for (uint32 m = 0; m < NkTexPresetCount(); ++m) {
		NkTexWorkshop a;
		const char *key = NkTexPresetAt(m).key;
		Verified(a.ChoosePreset(key) && a.open && !a.refusal && !a.NeedsSave(), "choisir un modele", key);
		NkVector<NkTexRampStop> c;
		const uint32 n = a.Colors(c);
		Verified(n >= 1, "la matiere a des couleurs a regler", key);
		const float32 red[3] = {0.8f, 0.02f, 0.02f};
		const NkString before = Text(a);
		Verified(n == 0 || a.SetColor(n - 1, red), "poser une couleur", a.message.CStr());
		a.Colors(c);
		Verified(n == 0 || (c.Size() == n && c[n - 1].c[0] > 0.78f && c[n - 1].c[1] < 0.03f),
				 "la couleur posee est celle qu'on relit", key);
		Verified(a.NeedsSave(), "une couleur changee est a enregistrer", key);
		a.Undo();
		Verified(Text(a) == before, "annuler rend la couleur", key);
	}
	{
		NkTexWorkshop a;
		Verified(!a.ChoosePreset("zorglub") && !a.open && a.refusal && !a.message.Empty(),
				 "un modele inconnu est refuse et dit");
		a.NewBlank();
		NkVector<NkTexRampStop> c;
		Verified(a.open && a.Colors(c) == 1 && a.canvas.NodeCount() == 2,
				 "la matiere vierge : une couleur et la sortie");
	}

	// ── 2. Un curseur glisse : UN cran ───────────────────────────────────────
	{
		NkTexWorkshop a;
		a.ChoosePreset("bois");
		const uint32 crans = a.doc.UndoCount();
		const NkString before = Text(a);
		graph::NkNodeId bruit = graph::NK_NODE_INVALID;
		for (uint32 i = 0; i < a.canvas.RawNodeCount(); ++i)
			if (const graph::NkNode *n = a.canvas.RawNodeAt(i); n && n->alive && n->type == NkString("bruit"))
				bruit = n->id;
		a.Grab();
		for (int32 i = 2; i < 32; ++i) {
			NkSnprintf(b, sizeof(b), "%d", i);
			a.Adjust(bruit, "echelle_x", b);
		}
		a.Release();
		NkSnprintf(b, sizeof(b), "%u crans", a.doc.UndoCount() - crans);
		Verified(a.doc.UndoCount() == crans + 1, "un curseur glisse est UN cran d'annulation", b);
		a.Undo();
		Verified(Text(a) == before, "et il s'annule d'un coup");
	}

	// ── 3. Le canevas ────────────────────────────────────────────────────────
	{
		NkTexWorkshop a;
		a.ChoosePreset("briques");
		graph::NkNodeId n = graph::NK_NODE_INVALID;
		for (uint32 i = 0; i < a.canvas.RawNodeCount() && n == graph::NK_NODE_INVALID; ++i)
			if (const graph::NkNode *q = a.canvas.RawNodeAt(i); q && q->alive)
				n = q->id;
		a.canvas.Find(n)->x += 55.f;
		Verified(a.ApplyCanvas() && a.doc.Graph().Find(n)->x == a.canvas.Find(n)->x,
				 "un noeud bouge sur la toile bouge dans le document", a.message.CStr());
		graph::NkGraphValue v;
		v.type = a.canvas.Find(n)->sockets[0].type;
		v.text = NkString("pas_une_valeur");
		const NkTexKind *nat = NkTexFindKind(a.canvas.Find(n)->type.CStr());
		a.canvas.SetProp(n, nat->settings[0].name, v);
		const NkString before = Text(a);
		const bool ok = a.ApplyCanvas();
		const graph::NkGraphValue *w = a.canvas.FindProp(n, nat->settings[0].name);
		Verified(!ok && a.refusal && !a.message.Empty() && Text(a) == before &&
					 (!w || !(w->text == NkString("pas_une_valeur"))),
				 "un geste refuse est dit, et la toile redevient le document", a.message.CStr());
	}

	// ── 4. Le fichier ────────────────────────────────────────────────────────
	{
		const char *F = "Build/banc_atelier.nktexg";
		NkTexWorkshop a, o;
		a.ChoosePreset("bois");
		a.Apply("variante taille=0.5");
		Verified(a.NeedsSave(), "modifiee : a enregistrer");
		Verified(a.Save(F) && !a.NeedsSave(), "enregistree", a.message.CStr());
		Verified(o.Open(F) && Text(o) == Text(a) && o.open && !o.NeedsSave(), "rouverte a l'identique",
				 o.message.CStr());
		Verified(!o.Open("Build/nexiste_pas.nktexg") && o.refusal && Text(o) == Text(a),
				 "un fichier absent est dit, la matiere reste");
		Verified(!a.Save("Z:/nulle/part/x.nktexg") && a.refusal, "un chemin impossible est dit");
	}

	// ── 5. La phrase, sans modele de langage ─────────────────────────────────
	{
		NkTexWorkshop a;
		a.Ask("un sol en marbre blanc");
		Verified(a.IsWaiting() && a.Session().Messages().Size() >= 2, "la demande attend une reponse");
		Verified(a.SolveWithoutModel() && a.open && !a.IsWaiting() && !a.message.Empty() && a.canvas.NodeCount() > 2,
				 "marbre blanc, sans modele", a.message.CStr());
		const uint32 crans = a.doc.UndoCount();
		a.Ask("plus sombre et un peu de mousse");
		Verified(a.SolveWithoutModel() && a.doc.UndoCount() == crans + 1, "une retouche est un cran", a.message.CStr());
		const NkString before = Text(a);
		a.Ask("zblorg krafuti");
		Verified(!a.SolveWithoutModel() && a.refusal && !a.message.Empty() && Text(a) == before,
				 "rien compris : c'est dit, et rien ne bouge", a.message.CStr());
	}

	// ── 6. La fabrique ───────────────────────────────────────────────────────
	{
		NkTexWorkshop a;
		a.ChoosePreset("briques");
		NkTexRenderWorker f;
		f.sizeFine = 128;
		f.Request(a.doc);
		NkTexRenderResult r;
		Verified(Attendre(f, r) && r.sketch && r.version == a.doc.Version() && r.error.Empty(), "l'esquisse d'abord",
				 r.error.CStr());
		NkSnprintf(b, sizeof(b), "%u vignettes, %u noeuds", (uint32)r.thumbnails.Size(), a.canvas.NodeCount());
		Verified(r.thumbnails.Size() == a.canvas.NodeCount(), "une vignette par noeud", b);
		Verified(Attendre(f, r) && !r.sketch && r.version == a.doc.Version(), "le rendu fin ensuite");
		NkTexMaps c;
		NkTexPixels p;
		a.doc.Compute(128, c);
		p.From(c.color, true);
		Verified(Pareils(p, r.flat), "la meme image que le calcul direct");
		Verified(r.repeat.w == 510 && r.object.w == 400, "repetee, et sur un objet");
		// dix reglages de suite : le dernier rendu est celui de la derniere version
		for (int32 i = 0; i < 10; ++i) {
			a.Apply(i & 1 ? "variante taille=2" : "variante relief=0.5");
			f.Request(a.doc);
		}
		uint32 recus = 0;
		while (Attendre(f, r)) {
			++recus;
			if (!r.sketch && r.version == a.doc.Version())
				break;
		}
		NkSnprintf(b, sizeof(b), "%u rendus, version %u sur %u", recus, r.version, a.doc.Version());
		Verified(r.version == a.doc.Version() && !r.sketch && recus <= 20, "le dernier rendu est la derniere version",
				 b);
		// la bibliotheque
		f.LibraryThumbnails(48);
		uint32 recu = 0, full = 0, i = 0;
		NkChrono t;
		while (recu < NkTexPresetCount() && t.Elapsed().ToMilliseconds() < 120000.0) {
			if (!f.ReceivePreset(i, p)) {
				NkChrono::Sleep((int64)2);
				continue;
			}
			recu += i == recu ? 1u : 0u;
			full += p.w == 48 && p.px.Size() == 48u * 48u * 4u ? 1u : 0u;
		}
		NkSnprintf(b, sizeof(b), "%u recues, %u pleines, %.0f ms", recu, full, t.Elapsed().ToMilliseconds());
		Verified(recu == NkTexPresetCount() && full == recu, "une vignette par modele", b);
	}
	if (cas)
		*cas = sCase;
	return sRed;
}
