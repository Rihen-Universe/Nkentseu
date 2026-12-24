// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Applications/NkTexGrapheBanc/src/reglages_cas.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// LES REGLAGES (NkTexReglages.h) : une image sur un nombre, les reglages de la matiere, et ce que le fichier en garde.
// Le juge d'une image qui varie est ecrit a part : le noeud calcule avec un nombre ORDINAIRE pour chaque valeur que
// l'image prend, et chaque pixel compare a celui de SA valeur.

#include "ia.h"

#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h"
#include "NKMath/NkFunctions.h"
#include "NKTexture/NkTexDocument.h"
#include "NKTexture/NkTexReglages.h"

using namespace nkentseu;
using namespace nkentseu::textures;

namespace {
	uint32 sCas = 0, sRouges = 0;
	constexpr int32 T = 64;

	void Verifie(bool ok, const char *nom, const char *detail = "") {
		++sCas;
		sRouges += ok ? 0u : 1u;
		if (ok)
			return;
		const char *const t[] = {"ROUGE ", nom, " : ", detail, "\n"};
		for (const char *x : t)
			NkFputs(x, NkStdStream::NK_StdStream_Output);
	}
	NkString Texte(const NkTexDocument &d) {
		NkString t;
		d.Write(t, true);
		return t;
	}
	bool Joue(NkTexDocument &d, const NkString &lignes, NkString &r) {
		return d.ExecuteText(lignes.CStr(), r) == 0u;
	}
	/// Le pire ecart entre deux images (le gris repete si l'une n'a qu'un canal).
	float32 Ecart(const NkTexImage *a, const NkTexImage *b) {
		if (!a || !b || a->w != b->w || a->channels != b->channels)
			return 1e9f;
		float32 pire = 0.f;
		for (usize i = 0; i < a->px.Size(); ++i) {
			const float32 e = a->px[i] - b->px[i], v = e < 0.f ? -e : e;
			pire = v > pire ? v : pire;
		}
		return pire;
	}
	/// Un noeud de ce type et de quoi nourrir ses entrees : des images qui varient, pour que ses reglages se voient.
	NkString Monter(const NkTexKind &n) {
		NkString t("ajouter bruit champ echelle=3 octaves=2\najouter cellules tuiles echelle=4\najouter rampe teintes \"arrets=0 #203050; 1 #e0b060\"\nrelier champ -> teintes\najouter ");
		t = t + NkString(n.key) + NkString(" lui\n");
		for (uint32 k = 0; k < n.nInputs; ++k)
			t = t + NkString("relier ") + NkString(n.inputs[k].color ? "teintes" : k & 1u ? "tuiles" : "champ") + NkString(" -> lui.") + NkString(n.inputs[k].name) + NkString("\n");
		return t;
	}

	/// Chaque nombre de chaque noeud : une image UNIE vaut le nombre qu'elle dit, au bit pres.
	void ImageUnie() {
		for (uint32 i = 0; i < NkTexKindCount(); ++i) {
			const NkTexKind &n = NkTexKindAt(i);
			if (NkString(n.key) == NkString("sortie"))
				continue;
			for (uint32 k = 0; k < n.nSettings; ++k) {
				const NkTexSetting &r = n.settings[k];
				if (!NkTexIsNumber(r))
					continue;
				float32 noir, blanc;
				NkTexImageRange(r, r.fallback, noir, blanc);
				Verifie(noir >= r.minimum && blanc <= r.maximum && noir < blanc, "plage proposee", r.name);
				const NkString nom = NkString(n.key) + NkString(".") + NkString(r.name);
				const float32 g = 0.25f;
				float32 v = noir + (blanc - noir) * g;
				v = r.category == NkTexCategory::NK_TexCategory_Integer ? math::NkFloor(v + 0.5f) : v;
				NkTexDocument a, b;
				NkString e;
				NkTexMaps c;
				const bool ok = Joue(a, Monter(n) + NkString("ajouter valeur gris valeur=0.25\nprise lui ") + NkString(r.name) + NkString(" ") + NkTexWriteNumber(noir) + NkString(" ") + NkTexWriteNumber(blanc) +
											NkString("\nrelier gris -> lui.") + NkString(r.name), e) &&
								Joue(b, Monter(n) + NkString("regler lui ") + NkString(r.name) + NkString("=") + NkTexWriteNumber(v), e);
				Verifie(ok && a.Compute(T, c, &e, true) && b.Compute(T, c, &e, true), nom.CStr(), e.CStr());
				for (uint32 s = 0; s < n.nOutputs && ok; ++s)
					Verifie(Ecart(a.evaluator.ImageOf(a.FindNode("lui"), s), b.evaluator.ImageOf(b.FindNode("lui"), s)) < 1e-5f, "image unie", nom.CStr());
			}
		}
	}

	/// Une image qui VARIE : la reference est une pile de calculs ordinaires, un par valeur du damier ou du degrade.
	void ImageVariee(const char *type, const char *reglage, float32 noir, float32 blanc, int32 marches, float32 seuil) {
		const NkTexKind &n = *NkTexFindKind(type);
		const bool entier = n.settings[n.FindSetting(reglage)].category == NkTexCategory::NK_TexCategory_Integer;
		const NkString nom = NkString(type) + NkString(".") + NkString(reglage);
		NkTexDocument a;
		NkString e;
		NkTexMaps c;
		NkString t = Monter(n) + NkString("ajouter degrade pente forme=horizontal\n");
		if (marches) { // un escalier : peu de valeurs, donc une reference exacte
			t = t + NkString("ajouter mosaique escalier colonnes=") + NkTexWriteNumber((float32)marches) + NkString(" rangees=1\nrelier pente -> escalier\n");
		}
		t = t + NkString("relier ") + NkString(marches ? "escalier" : "pente") + NkString(" -> lui.") + NkString(reglage) + NkString("\nprise lui ") + NkString(reglage) + NkString(" ") + NkTexWriteNumber(noir) + NkString(" ") + NkTexWriteNumber(blanc);
		Verifie(Joue(a, t, e) && a.Compute(T, c, &e, true), "image variee : monter", (nom + NkString(" ") + e).CStr());
		const NkTexImage *guide = a.evaluator.ImageOf(a.FindNode(marches ? "escalier" : "pente")), *vu = a.evaluator.ImageOf(a.FindNode("lui"));
		if (!guide || !vu)
			return;
		float32 pire = 0.f;
		bool bouge = false;
		NkTexDocument b;
		Verifie(Joue(b, Monter(n), e), "image variee : reference", e.CStr());
		for (int32 x = 0; x < T; ++x) { // une colonne du degrade a une seule valeur
			float32 v = noir + (blanc - noir) * guide->Gray(x, 0);
			v = entier ? math::NkFloor(v + 0.5f) : v;
			(void)b.Execute((NkString("regler lui ") + NkString(reglage) + NkString("=") + NkTexWriteNumber(v)).CStr(), e);
			(void)b.Compute(T, c, &e, true);
			const NkTexImage *q = b.evaluator.ImageOf(b.FindNode("lui"));
			for (int32 y = 0; q && y < T; ++y)
				for (int32 k = 0; k < q->channels; ++k) {
					const float32 d = q->Channel(x, y, k) - vu->Channel(x, y, k), m = d < 0.f ? -d : d;
					pire = m > pire ? m : pire;
					bouge = bouge || q->Channel(x, y, k) != vu->Channel(0, y, k);
				}
		}
		char l[64];
		NkSnprintf(l, sizeof(l), "%s : ecart %.4f", nom.CStr(), (double)pire);
		Verifie(pire <= seuil, "image variee : chaque pixel a la valeur que l'image lui dit", l);
		Verifie(bouge, "image variee : elle change quelque chose", nom.CStr());
	}

	void Fichier() {
		NkTexDocument d;
		NkString r, r2;
		Verifie(Joue(d, NkString("ajouter bruit taches\najouter briques mur colonnes=6\nrelier mur -> sortie.couleur\nregler mur joint=taches\nrelier taches -> mur.decalage\nexposer mur colonnes \"Colonnes ; du mur\"\nexposer mur joint"), r), "ouvrir par un reglage, et par un fil", r.CStr());
		const graph::NkNodeGraph &g = d.Graph();
		const graph::NkNode *m = g.Find(d.FindNode("mur"));
		NkVector<NkTexSocketImage> p;
		NkTexReadSockets(g, m->id, p);
		Verifie(p.Size() == 2u && m->sockets.Size() == 5u && g.LinkCount() == 3u, "deux prises, deux fils");
		NkVector<NkTexExpose> ex;
		NkTexReadExposed(g, ex);
		Verifie(ex.Size() == 2u && ex[0].name == NkString("Colonnes  du mur") && ex[1].name == NkString("joint"), "les reglages de la matiere", ex.Size() ? ex[0].name.CStr() : "");
		const NkString t = Texte(d);
		NkTexDocument b;
		Verifie(b.Read(t.CStr(), &r) && Texte(b) == t, "le fichier garde les prises, leurs plages et les exposes", r.CStr());
		NkTexMaps x, y;
		Verifie(d.Compute(T, x) && b.Compute(T, y) && Ecart(&x.color, &y.color) == 0.f, "relu, la meme image");
		// la plage, la fermeture : le fil de l'autre reste
		Verifie(d.Execute("prise mur joint 0.01 0.05", r), "changer la plage", r.CStr());
		Verifie(d.Execute("prise mur joint non", r) && g.LinkCount() == 2u, "fermer : son fil part, l'autre reste", r.CStr());
		m = g.Find(d.FindNode("mur"));
		Verifie(m->FindSocket("joint", graph::NkSocketDir::NK_SocketDir_Input) < 0 && g.IncomingOf(m->id, m->FindSocket("decalage", graph::NkSocketDir::NK_SocketDir_Input)) != nullptr, "la prise fermee n'est plus la");
		Verifie(d.Undo() && d.Undo() && Texte(d) == t, "deux annulations rendent le document au caractere pres");
		// copie et remplacement
		Verifie(d.Execute("dupliquer mur mur2", r), "copier", r.CStr());
		m = g.Find(d.FindNode("mur2"));
		Verifie(m && g.IncomingOf(m->id, m->FindSocket("joint", graph::NkSocketDir::NK_SocketDir_Input)) != nullptr, "la copie lit les memes images");
		Verifie(d.Execute("remplacer mur2 damier", r), "remplacer", r.CStr());
		m = g.Find(d.FindNode("mur2"));
		Verifie(m && m->sockets.Size() == 1u, "un type sans ce reglage perd la prise, sans la brancher ailleurs");
		Verifie(d.Execute("retirer taches", r) && d.Compute(T, x, &r), "retirer l'image : le reglage reprend son nombre", r.CStr());
		Verifie(d.Execute("exposer mur colonnes non", r), "retirer des reglages de la matiere", r.CStr());
		NkTexReadExposed(g, ex);
		Verifie(ex.Size() == 1u, "un seul reste");
		// les refus
		static const char *const kNon[] = {"prise mur sens", "prise mur inconnu", "prise sortie relief", "prise mur joint 0 9", "prise mur joint 1", "exposer mur inconnu", "prise", "relier mur -> mur.joint"};
		for (const char *c : kNon) {
			const NkString avant = Texte(d);
			Verifie(!d.Execute(c, r) && r.Size() > 10u && Texte(d) == avant, "refus motive, rien ne bouge", c);
		}
		Verifie(d.ExecuteText("prise mur joint\nprise mur decalage\nprise mur adouci", r) == 0u && !d.Execute("prise mur graine", r2), "trois images au plus sur un noeud", (r + r2).CStr());
	}

	/// Ce que l'ecran montre vient du catalogue : des principaux partout, un groupe, aucune cle qui en cache une autre.
	/// Deux noeuds qui se touchent, chacun a la taille qu'il a avec ses reglages.
	uint32 Touchent(const graph::NkNodeGraph &g) {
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
	/// Les noeuds portent leurs reglages, donc ils sont plus hauts : rangees, aucune matiere ne les superpose ; et un fichier
	/// range a l'ancien pas (230 x 250) s'ecarte a l'ouverture sans changer d'ordre ni d'image.
	void Places() {
		uint32 serrees = 0;
		for (uint32 m = 0; m < NkTexPresetCount(); ++m) {
			const char *const cle = NkTexPresetAt(m).key;
			NkTexDocument d;
			NkString rep;
			if (!d.Execute((NkString("modele ") + NkString(cle)).CStr(), rep))
				continue;
			Verifie(Touchent(d.Graph()) == 0u, "places : une matiere rangee ne superpose aucun noeud", cle);
			// l'ancien rangement, rejoue par colonne
			NkVector<float32> xs, ys;
			const graph::NkNodeGraph &g = d.Graph();
			NkString vieux;
			for (uint32 i = 0; i < g.RawNodeCount(); ++i) {
				const graph::NkNode *const n = g.RawNodeAt(i);
				if (!n || !n->alive)
					continue;
				uint32 rang = 0;
				for (uint32 j = 0; j < g.RawNodeCount(); ++j) {
					const graph::NkNode *const q = g.RawNodeAt(j);
					rang += q && q->alive && q->x == n->x && q->y < n->y ? 1u : 0u;
				}
				const float32 col = math::NkFloor(n->x / (NK_TEX_NODE_LARGE + 70.f) + 0.5f);
				vieux = vieux + NkString("placer ") + n->label + NkString(" ") + NkTexWriteNumber(col * 230.f) + NkString(" ") + NkTexWriteNumber((float32)rang * 250.f) + NkString("\n");
			}
			NkString e;
			(void)d.ExecuteText(vieux.CStr(), e);
			const uint32 avant = Touchent(g);
			const uint64 image = d.Version();
			const bool bouge = d.SpreadOut();
			serrees += avant ? 1u : 0u;
			Verifie(Touchent(g) == 0u && d.Version() == image, "places : un fichier d'avant s'ecarte a l'ouverture", cle);
			Verifie(!avant || bouge, "places : un fichier serre a bouge", cle);
			Verifie(!d.SpreadOut(), "places : une seconde ouverture ne bouge plus rien", cle);
		}
		Verifie(serrees > 5u, "places : l'ancien pas superposait bien des noeuds (sinon ce temoin ne dit rien)");
	}

	void Catalogue() {
		for (uint32 i = 0; i < NkTexKindCount(); ++i) {
			const NkTexKind &n = NkTexKindAt(i);
			uint32 q[3];
			const uint32 c = NkTexMainOnes(n, q), vus = NkTexSeenSettings(n);
			bool texte = false;
			for (uint32 k = 0; k < n.nSettings; ++k) {
				texte = texte || n.settings[k].category == NkTexCategory::NK_TexCategory_Text;
				Verifie(n.FindInput(n.settings[k].name) < 0, "un reglage et une entree du meme nom", n.key);
				Verifie(n.settings[k].help && n.settings[k].help[0], "un reglage sans aide", n.key);
			}
			Verifie(c <= 3u && (c || !vus || texte), "les reglages montres sur le noeud", n.key);
			for (uint32 k = 0; k < c; ++k)
				Verifie(q[k] < n.nSettings && !n.settings[q[k]].layer, "un principal qu'on voit", n.key);
		}
	}
} // namespace

unsigned BancReglages(unsigned *cas) {
	sCas = sRouges = 0;
	Catalogue();
	ImageUnie();
	Places();
	// en escalier : la reference est exacte ; en degrade : entre deux niveaux, un passage
	ImageVariee("briques", "joint", 0.f, 0.2f, 4, 0.02f);
	ImageVariee("briques", "colonnes", 1.f, 9.f, 0, 1e-5f);
	ImageVariee("bruit", "octaves", 1.f, 8.f, 0, 1e-5f);
	ImageVariee("valeur", "valeur", 0.f, 1.f, 0, 1e-4f);
	ImageVariee("niveaux", "gamma", 0.5f, 4.f, 0, 0.01f);
	ImageVariee("teinte", "saturation", 0.f, 2.f, 0, 0.02f);
	ImageVariee("forme", "taille", 0.2f, 1.f, 4, 0.02f);
	ImageVariee("flou", "rayon", 0.f, 0.05f, 0, 0.03f);
	ImageVariee("melange", "opacite", 0.f, 1.f, 0, 1e-4f);
	Fichier();
	*cas = sCas;
	return sRouges;
}
