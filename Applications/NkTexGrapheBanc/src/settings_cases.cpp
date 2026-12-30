/**
 * @file settings_cases.cpp
 * @brief @File    Applications/NkTexGrapheBanc/src/settings_cases.cpp
 * @details LES REGLAGES (NkTexSettings.h) : une image sur un nombre, les reglages de la matiere, et ce que le fichier en garde.
 *          Le juge d'une image qui varie est ecrit a part : le noeud calcule avec un nombre ORDINAIRE pour chaque valeur que
 *          l'image prend, et chaque pixel compare a celui de SA valeur.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "ai.h"

#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h"
#include "NKMath/NkFunctions.h"
#include "NKTexture/NkTexDocument.h"
#include "NKTexture/NkTexSettings.h"

using namespace nkentseu;
using namespace nkentseu::textures;

namespace {
	uint32 sCase = 0, sRed = 0;
	constexpr int32 T = 64;

	void Verified(bool ok, const char *name, const char *detail = "") {
		++sCase;
		sRed += ok ? 0u : 1u;
		if (ok)
			return;
		const char *const t[] = {"ROUGE ", name, " : ", detail, "\n"};
		for (const char *x : t)
			NkFputs(x, NkStdStream::NK_StdStream_Output);
	}

	NkString Text(const NkTexDocument &d) {
		NkString t;
		d.Write(t, true);
		return t;
	}

	bool Played(NkTexDocument &d, const NkString &lines, NkString &r) {
		return d.ExecuteText(lines.CStr(), r) == 0u;
	}

	/// Le pire ecart entre deux images (le gris repete si l'une n'a qu'un canal).
	float32 Gap(const NkTexImage *a, const NkTexImage *b) {
		if (!a || !b || a->w != b->w || a->channels != b->channels)
			return 1e9f;
		float32 worst = 0.f;
		for (usize i = 0; i < a->px.Size(); ++i) {
			const float32 e = a->px[i] - b->px[i], v = e < 0.f ? -e : e;
			worst = v > worst ? v : worst;
		}
		return worst;
	}

	/// Un noeud de ce type et de quoi nourrir ses entrees : des images qui varient, pour que ses reglages se voient.
	NkString Monter(const NkTexKind &n) {
		NkString t("ajouter bruit champ echelle=3 octaves=2\najouter cellules tuiles echelle=4\najouter rampe teintes "
				   "\"arrets=0 #203050; 1 #e0b060\"\nrelier champ -> teintes\najouter ");
		t = t + NkString(n.key) + NkString(" lui\n");
		for (uint32 k = 0; k < n.nInputs; ++k)
			t = t + NkString("relier ") +
				NkString(n.inputs[k].color ? "teintes"
						 : k & 1u		   ? "tuiles"
										   : "champ") +
				NkString(" -> lui.") + NkString(n.inputs[k].name) + NkString("\n");
		return t;
	}

	/// Chaque nombre de chaque noeud : une image UNIE vaut le nombre qu'elle dit, au bit pres.
	void PlainImage() {
		for (uint32 i = 0; i < NkTexKindCount(); ++i) {
			const NkTexKind &n = NkTexKindAt(i);
			if (NkString(n.key) == NkString("sortie"))
				continue;
			for (uint32 k = 0; k < n.nSettings; ++k) {
				const NkTexSetting &r = n.settings[k];
				if (!NkTexIsNumber(r))
					continue;
				float32 noir, white;
				NkTexImageRange(r, r.fallback, noir, white);
				Verified(noir >= r.minimum && white <= r.maximum && noir < white, "plage proposee", r.name);
				const NkString name = NkString(n.key) + NkString(".") + NkString(r.name);
				const float32 g = 0.25f;
				float32 v = noir + (white - noir) * g;
				v = r.category == NkTexCategory::NK_TexCategory_Integer ? math::NkFloor(v + 0.5f) : v;
				NkTexDocument a, b;
				NkString e;
				NkTexMaps c;
				const bool ok =
					Played(a,
						   Monter(n) + NkString("ajouter valeur gris valeur=0.25\nprise lui ") + NkString(r.name) +
							   NkString(" ") + NkTexWriteNumber(noir) + NkString(" ") + NkTexWriteNumber(white) +
							   NkString("\nrelier gris -> lui.") + NkString(r.name),
						   e) &&
					Played(b,
						   Monter(n) + NkString("regler lui ") + NkString(r.name) + NkString("=") + NkTexWriteNumber(v),
						   e);
				Verified(ok && a.Compute(T, c, &e, true) && b.Compute(T, c, &e, true), name.CStr(), e.CStr());
				for (uint32 s = 0; s < n.nOutputs && ok; ++s)
					Verified(Gap(a.evaluator.ImageOf(a.FindNode("lui"), s), b.evaluator.ImageOf(b.FindNode("lui"), s)) <
								 1e-5f,
							 "image unie", name.CStr());
			}
		}
	}

	/// Une image qui VARIE : la reference est une pile de calculs ordinaires, un par valeur du damier ou du degrade.
	void VariedImage(const char *type, const char *reglage, float32 noir, float32 white, int32 marches,
					 float32 threshold) {
		const NkTexKind &n = *NkTexFindKind(type);
		const bool entier = n.settings[n.FindSetting(reglage)].category == NkTexCategory::NK_TexCategory_Integer;
		const NkString name = NkString(type) + NkString(".") + NkString(reglage);
		NkTexDocument a;
		NkString e;
		NkTexMaps c;
		NkString t = Monter(n) + NkString("ajouter degrade pente forme=horizontal\n");
		if (marches) { // un escalier : peu de valeurs, donc une reference exacte
			t = t + NkString("ajouter mosaique escalier colonnes=") + NkTexWriteNumber((float32)marches) +
				NkString(" rangees=1\nrelier pente -> escalier\n");
		}
		t = t + NkString("relier ") + NkString(marches ? "escalier" : "pente") + NkString(" -> lui.") +
			NkString(reglage) + NkString("\nprise lui ") + NkString(reglage) + NkString(" ") + NkTexWriteNumber(noir) +
			NkString(" ") + NkTexWriteNumber(white);
		Verified(Played(a, t, e) && a.Compute(T, c, &e, true), "image variee : monter",
				 (name + NkString(" ") + e).CStr());
		const NkTexImage *guide = a.evaluator.ImageOf(a.FindNode(marches ? "escalier" : "pente")),
						 *vu = a.evaluator.ImageOf(a.FindNode("lui"));
		if (!guide || !vu)
			return;
		float32 worst = 0.f;
		bool bouge = false;
		NkTexDocument b;
		Verified(Played(b, Monter(n), e), "image variee : reference", e.CStr());
		for (int32 x = 0; x < T; ++x) { // une colonne du degrade a une seule valeur
			float32 v = noir + (white - noir) * guide->Gray(x, 0);
			v = entier ? math::NkFloor(v + 0.5f) : v;
			(void)b.Execute((NkString("regler lui ") + NkString(reglage) + NkString("=") + NkTexWriteNumber(v)).CStr(),
							e);
			(void)b.Compute(T, c, &e, true);
			const NkTexImage *q = b.evaluator.ImageOf(b.FindNode("lui"));
			for (int32 y = 0; q && y < T; ++y)
				for (int32 k = 0; k < q->channels; ++k) {
					const float32 d = q->Channel(x, y, k) - vu->Channel(x, y, k), m = d < 0.f ? -d : d;
					worst = m > worst ? m : worst;
					bouge = bouge || q->Channel(x, y, k) != vu->Channel(0, y, k);
				}
		}
		char l[64];
		NkSnprintf(l, sizeof(l), "%s : ecart %.4f", name.CStr(), (double)worst);
		Verified(worst <= threshold, "image variee : chaque pixel a la valeur que l'image lui dit", l);
		Verified(bouge, "image variee : elle change quelque chose", name.CStr());
	}

	void File() {
		NkTexDocument d;
		NkString r, r2;
		Verified(Played(d,
						NkString("ajouter bruit taches\najouter briques mur colonnes=6\nrelier mur -> "
								 "sortie.couleur\nregler mur joint=taches\nrelier taches -> mur.decalage\nexposer mur "
								 "colonnes \"Colonnes ; du mur\"\nexposer mur joint"),
						r),
				 "ouvrir par un reglage, et par un fil", r.CStr());
		const graph::NkNodeGraph &g = d.Graph();
		const graph::NkNode *m = g.Find(d.FindNode("mur"));
		NkVector<NkTexSocketImage> p;
		NkTexReadSockets(g, m->id, p);
		Verified(p.Size() == 2u && m->sockets.Size() == 5u && g.LinkCount() == 3u, "deux prises, deux fils");
		NkVector<NkTexExpose> ex;
		NkTexReadExposed(g, ex);
		Verified(ex.Size() == 2u && ex[0].name == NkString("Colonnes  du mur") && ex[1].name == NkString("joint"),
				 "les reglages de la matiere", ex.Size() ? ex[0].name.CStr() : "");
		const NkString t = Text(d);
		NkTexDocument b;
		Verified(b.Read(t.CStr(), &r) && Text(b) == t, "le fichier garde les prises, leurs plages et les exposes",
				 r.CStr());
		NkTexMaps x, y;
		Verified(d.Compute(T, x) && b.Compute(T, y) && Gap(&x.color, &y.color) == 0.f, "relu, la meme image");
		// la plage, la fermeture : le fil de l'autre reste
		Verified(d.Execute("prise mur joint 0.01 0.05", r), "changer la plage", r.CStr());
		Verified(d.Execute("prise mur joint non", r) && g.LinkCount() == 2u, "fermer : son fil part, l'autre reste",
				 r.CStr());
		m = g.Find(d.FindNode("mur"));
		Verified(m->FindSocket("joint", graph::NkSocketDir::NK_SocketDir_Input) < 0 &&
					 g.IncomingOf(m->id, m->FindSocket("decalage", graph::NkSocketDir::NK_SocketDir_Input)) != nullptr,
				 "la prise fermee n'est plus la");
		Verified(d.Undo() && d.Undo() && Text(d) == t, "deux annulations rendent le document au caractere pres");
		// copie et remplacement
		Verified(d.Execute("dupliquer mur mur2", r), "copier", r.CStr());
		m = g.Find(d.FindNode("mur2"));
		Verified(m && g.IncomingOf(m->id, m->FindSocket("joint", graph::NkSocketDir::NK_SocketDir_Input)) != nullptr,
				 "la copie lit les memes images");
		Verified(d.Execute("remplacer mur2 damier", r), "remplacer", r.CStr());
		m = g.Find(d.FindNode("mur2"));
		Verified(m && m->sockets.Size() == 1u, "un type sans ce reglage perd la prise, sans la brancher ailleurs");
		Verified(d.Execute("retirer taches", r) && d.Compute(T, x, &r),
				 "retirer l'image : le reglage reprend son nombre", r.CStr());
		Verified(d.Execute("exposer mur colonnes non", r), "retirer des reglages de la matiere", r.CStr());
		NkTexReadExposed(g, ex);
		Verified(ex.Size() == 1u, "un seul reste");
		// les refus
		static const char *const kNon[] = {"prise mur sens",
										   "prise mur inconnu",
										   "prise sortie relief",
										   "prise mur joint 0 9",
										   "prise mur joint 1",
										   "exposer mur inconnu",
										   "prise",
										   "relier mur -> mur.joint"};
		for (const char *c : kNon) {
			const NkString before = Text(d);
			Verified(!d.Execute(c, r) && r.Size() > 10u && Text(d) == before, "refus motive, rien ne bouge", c);
		}
		Verified(d.ExecuteText("prise mur joint\nprise mur decalage\nprise mur adouci", r) == 0u &&
					 !d.Execute("prise mur graine", r2),
				 "trois images au plus sur un noeud", (r + r2).CStr());
	}

	/// Ce que l'ecran montre vient du catalogue : des principaux partout, un groupe, aucune cle qui en cache une autre.
	/// Deux noeuds qui se touchent, chacun a la taille qu'il a avec ses reglages.
	uint32 Touching(const graph::NkNodeGraph &g) {
		uint32 n = 0;
		for (uint32 i = 0; i < g.RawNodeCount(); ++i)
			for (uint32 j = i + 1; j < g.RawNodeCount(); ++j) {
				const graph::NkNode *a = g.RawNodeAt(i), *b = g.RawNodeAt(j);
				if (!a || !b || !a->alive || !b->alive)
					continue;
				const NkTexKind *const ta = NkTexFindKind(a->type.CStr()), *const tb = NkTexFindKind(b->type.CStr());
				const float32 ha = ta ? NkTexNodeHeight(*ta) : 0.f, hb = tb ? NkTexNodeHeight(*tb) : 0.f;
				const bool x = a->x < b->x + NK_TEX_NODE_LARGE && b->x < a->x + NK_TEX_NODE_LARGE;
				n += x && a->y < b->y + hb && b->y < a->y + ha ? 1u : 0u;
			}
		return n;
	}

	/// Les noeuds portent leurs reglages, donc ils sont plus hauts : rangees, aucune matiere ne les superpose ; et un
	/// fichier range a l'ancien pas (230 x 250) s'ecarte a l'ouverture sans changer d'ordre ni d'image.
	void Slots() {
		uint32 tight = 0;
		for (uint32 m = 0; m < NkTexPresetCount(); ++m) {
			const char *const key = NkTexPresetAt(m).key;
			NkTexDocument d;
			NkString rep;
			if (!d.Execute((NkString("modele ") + NkString(key)).CStr(), rep))
				continue;
			Verified(Touching(d.Graph()) == 0u, "places : une matiere rangee ne superpose aucun noeud", key);
			// l'ancien rangement, rejoue par colonne
			NkVector<float32> xs, ys;
			const graph::NkNodeGraph &g = d.Graph();
			NkString vieux;
			for (uint32 i = 0; i < g.RawNodeCount(); ++i) {
				const graph::NkNode *const n = g.RawNodeAt(i);
				if (!n || !n->alive)
					continue;
				uint32 rank = 0;
				for (uint32 j = 0; j < g.RawNodeCount(); ++j) {
					const graph::NkNode *const q = g.RawNodeAt(j);
					rank += q && q->alive && q->x == n->x && q->y < n->y ? 1u : 0u;
				}
				const float32 col = math::NkFloor(n->x / (NK_TEX_NODE_LARGE + 70.f) + 0.5f);
				vieux = vieux + NkString("placer ") + n->label + NkString(" ") + NkTexWriteNumber(col * 230.f) +
						NkString(" ") + NkTexWriteNumber((float32)rank * 250.f) + NkString("\n");
			}
			NkString e;
			(void)d.ExecuteText(vieux.CStr(), e);
			const uint32 before = Touching(g);
			const uint64 image = d.Version();
			const bool bouge = d.SpreadOut();
			tight += before ? 1u : 0u;
			Verified(Touching(g) == 0u && d.Version() == image, "places : un fichier d'avant s'ecarte a l'ouverture",
					 key);
			Verified(!before || bouge, "places : un fichier serre a bouge", key);
			Verified(!d.SpreadOut(), "places : une seconde ouverture ne bouge plus rien", key);
		}
		Verified(tight > 5u, "places : l'ancien pas superposait bien des noeuds (sinon ce temoin ne dit rien)");
	}

	void Catalogue() {
		for (uint32 i = 0; i < NkTexKindCount(); ++i) {
			const NkTexKind &n = NkTexKindAt(i);
			uint32 q[3];
			const uint32 c = NkTexMainOnes(n, q), vus = NkTexSeenSettings(n);
			bool text = false;
			for (uint32 k = 0; k < n.nSettings; ++k) {
				text = text || n.settings[k].category == NkTexCategory::NK_TexCategory_Text;
				Verified(n.FindInput(n.settings[k].name) < 0, "un reglage et une entree du meme nom", n.key);
				Verified(n.settings[k].help && n.settings[k].help[0], "un reglage sans aide", n.key);
			}
			Verified(c <= 3u && (c || !vus || text), "les reglages montres sur le noeud", n.key);
			for (uint32 k = 0; k < c; ++k)
				Verified(q[k] < n.nSettings && !n.settings[q[k]].layer, "un principal qu'on voit", n.key);
		}
	}
} // namespace

unsigned BenchSettings(unsigned *cas) {
	sCase = sRed = 0;
	Catalogue();
	PlainImage();
	Slots();
	// en escalier : la reference est exacte ; en degrade : entre deux niveaux, un passage
	VariedImage("briques", "joint", 0.f, 0.2f, 4, 0.02f);
	VariedImage("briques", "colonnes", 1.f, 9.f, 0, 1e-5f);
	VariedImage("bruit", "octaves", 1.f, 8.f, 0, 1e-5f);
	VariedImage("valeur", "valeur", 0.f, 1.f, 0, 1e-4f);
	VariedImage("niveaux", "gamma", 0.5f, 4.f, 0, 0.01f);
	VariedImage("teinte", "saturation", 0.f, 2.f, 0, 0.02f);
	VariedImage("forme", "taille", 0.2f, 1.f, 4, 0.02f);
	VariedImage("flou", "rayon", 0.f, 0.05f, 0, 0.03f);
	VariedImage("melange", "opacite", 0.f, 1.f, 0, 1e-4f);
	File();
	*cas = sCase;
	return sRed;
}
