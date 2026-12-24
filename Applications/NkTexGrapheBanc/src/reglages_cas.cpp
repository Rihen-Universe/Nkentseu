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
		d.Ecrire(t, true);
		return t;
	}
	bool Joue(NkTexDocument &d, const NkString &lignes, NkString &r) {
		return d.ExecuterTexte(lignes.CStr(), r) == 0u;
	}
	/// Le pire ecart entre deux images (le gris repete si l'une n'a qu'un canal).
	float32 Ecart(const NkTexImage *a, const NkTexImage *b) {
		if (!a || !b || a->w != b->w || a->canaux != b->canaux)
			return 1e9f;
		float32 pire = 0.f;
		for (usize i = 0; i < a->px.Size(); ++i) {
			const float32 e = a->px[i] - b->px[i], v = e < 0.f ? -e : e;
			pire = v > pire ? v : pire;
		}
		return pire;
	}
	/// Un noeud de ce type et de quoi nourrir ses entrees : des images qui varient, pour que ses reglages se voient.
	NkString Monter(const NkTexNature &n) {
		NkString t("ajouter bruit champ echelle=3 octaves=2\najouter cellules tuiles echelle=4\najouter rampe teintes \"arrets=0 #203050; 1 #e0b060\"\nrelier champ -> teintes\najouter ");
		t = t + NkString(n.cle) + NkString(" lui\n");
		for (uint32 k = 0; k < n.nEntrees; ++k)
			t = t + NkString("relier ") + NkString(n.entrees[k].couleur ? "teintes" : k & 1u ? "tuiles" : "champ") + NkString(" -> lui.") + NkString(n.entrees[k].nom) + NkString("\n");
		return t;
	}

	/// Chaque nombre de chaque noeud : une image UNIE vaut le nombre qu'elle dit, au bit pres.
	void ImageUnie() {
		for (uint32 i = 0; i < NkTexNatureCount(); ++i) {
			const NkTexNature &n = NkTexNatureAt(i);
			if (NkString(n.cle) == NkString("sortie"))
				continue;
			for (uint32 k = 0; k < n.nReglages; ++k) {
				const NkTexReglage &r = n.reglages[k];
				if (!NkTexEstNombre(r))
					continue;
				float32 noir, blanc;
				NkTexPlageImage(r, r.defaut, noir, blanc);
				Verifie(noir >= r.mini && blanc <= r.maxi && noir < blanc, "plage proposee", r.nom);
				const NkString nom = NkString(n.cle) + NkString(".") + NkString(r.nom);
				const float32 g = 0.25f;
				float32 v = noir + (blanc - noir) * g;
				v = r.genre == NkTexGenre::NK_ENTIER ? math::NkFloor(v + 0.5f) : v;
				NkTexDocument a, b;
				NkString e;
				NkTexCartes c;
				const bool ok = Joue(a, Monter(n) + NkString("ajouter valeur gris valeur=0.25\nprise lui ") + NkString(r.nom) + NkString(" ") + NkTexEcrireNombre(noir) + NkString(" ") + NkTexEcrireNombre(blanc) +
											NkString("\nrelier gris -> lui.") + NkString(r.nom), e) &&
								Joue(b, Monter(n) + NkString("regler lui ") + NkString(r.nom) + NkString("=") + NkTexEcrireNombre(v), e);
				Verifie(ok && a.Calculer(T, c, &e, true) && b.Calculer(T, c, &e, true), nom.CStr(), e.CStr());
				for (uint32 s = 0; s < n.nSorties && ok; ++s)
					Verifie(Ecart(a.calcul.ImageDe(a.Trouve("lui"), s), b.calcul.ImageDe(b.Trouve("lui"), s)) < 1e-5f, "image unie", nom.CStr());
			}
		}
	}

	/// Une image qui VARIE : la reference est une pile de calculs ordinaires, un par valeur du damier ou du degrade.
	void ImageVariee(const char *type, const char *reglage, float32 noir, float32 blanc, int32 marches, float32 seuil) {
		const NkTexNature &n = *NkTexTrouveNature(type);
		const bool entier = n.reglages[n.TrouveReglage(reglage)].genre == NkTexGenre::NK_ENTIER;
		const NkString nom = NkString(type) + NkString(".") + NkString(reglage);
		NkTexDocument a;
		NkString e;
		NkTexCartes c;
		NkString t = Monter(n) + NkString("ajouter degrade pente forme=horizontal\n");
		if (marches) { // un escalier : peu de valeurs, donc une reference exacte
			t = t + NkString("ajouter mosaique escalier colonnes=") + NkTexEcrireNombre((float32)marches) + NkString(" rangees=1\nrelier pente -> escalier\n");
		}
		t = t + NkString("relier ") + NkString(marches ? "escalier" : "pente") + NkString(" -> lui.") + NkString(reglage) + NkString("\nprise lui ") + NkString(reglage) + NkString(" ") + NkTexEcrireNombre(noir) + NkString(" ") + NkTexEcrireNombre(blanc);
		Verifie(Joue(a, t, e) && a.Calculer(T, c, &e, true), "image variee : monter", (nom + NkString(" ") + e).CStr());
		const NkTexImage *guide = a.calcul.ImageDe(a.Trouve(marches ? "escalier" : "pente")), *vu = a.calcul.ImageDe(a.Trouve("lui"));
		if (!guide || !vu)
			return;
		float32 pire = 0.f;
		bool bouge = false;
		NkTexDocument b;
		Verifie(Joue(b, Monter(n), e), "image variee : reference", e.CStr());
		for (int32 x = 0; x < T; ++x) { // une colonne du degrade a une seule valeur
			float32 v = noir + (blanc - noir) * guide->Gris(x, 0);
			v = entier ? math::NkFloor(v + 0.5f) : v;
			(void)b.Executer((NkString("regler lui ") + NkString(reglage) + NkString("=") + NkTexEcrireNombre(v)).CStr(), e);
			(void)b.Calculer(T, c, &e, true);
			const NkTexImage *q = b.calcul.ImageDe(b.Trouve("lui"));
			for (int32 y = 0; q && y < T; ++y)
				for (int32 k = 0; k < q->canaux; ++k) {
					const float32 d = q->Canal(x, y, k) - vu->Canal(x, y, k), m = d < 0.f ? -d : d;
					pire = m > pire ? m : pire;
					bouge = bouge || q->Canal(x, y, k) != vu->Canal(0, y, k);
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
		const graph::NkNodeGraph &g = d.Graphe();
		const graph::NkNode *m = g.Find(d.Trouve("mur"));
		NkVector<NkTexPriseImage> p;
		NkTexLirePrises(g, m->id, p);
		Verifie(p.Size() == 2u && m->sockets.Size() == 5u && g.LinkCount() == 3u, "deux prises, deux fils");
		NkVector<NkTexExpose> ex;
		NkTexLireExposes(g, ex);
		Verifie(ex.Size() == 2u && ex[0].nom == NkString("Colonnes  du mur") && ex[1].nom == NkString("joint"), "les reglages de la matiere", ex.Size() ? ex[0].nom.CStr() : "");
		const NkString t = Texte(d);
		NkTexDocument b;
		Verifie(b.Lire(t.CStr(), &r) && Texte(b) == t, "le fichier garde les prises, leurs plages et les exposes", r.CStr());
		NkTexCartes x, y;
		Verifie(d.Calculer(T, x) && b.Calculer(T, y) && Ecart(&x.couleur, &y.couleur) == 0.f, "relu, la meme image");
		// la plage, la fermeture : le fil de l'autre reste
		Verifie(d.Executer("prise mur joint 0.01 0.05", r), "changer la plage", r.CStr());
		Verifie(d.Executer("prise mur joint non", r) && g.LinkCount() == 2u, "fermer : son fil part, l'autre reste", r.CStr());
		m = g.Find(d.Trouve("mur"));
		Verifie(m->FindSocket("joint", graph::NkSocketDir::Input) < 0 && g.IncomingOf(m->id, m->FindSocket("decalage", graph::NkSocketDir::Input)) != nullptr, "la prise fermee n'est plus la");
		Verifie(d.Annuler() && d.Annuler() && Texte(d) == t, "deux annulations rendent le document au caractere pres");
		// copie et remplacement
		Verifie(d.Executer("dupliquer mur mur2", r), "copier", r.CStr());
		m = g.Find(d.Trouve("mur2"));
		Verifie(m && g.IncomingOf(m->id, m->FindSocket("joint", graph::NkSocketDir::Input)) != nullptr, "la copie lit les memes images");
		Verifie(d.Executer("remplacer mur2 damier", r), "remplacer", r.CStr());
		m = g.Find(d.Trouve("mur2"));
		Verifie(m && m->sockets.Size() == 1u, "un type sans ce reglage perd la prise, sans la brancher ailleurs");
		Verifie(d.Executer("retirer taches", r) && d.Calculer(T, x, &r), "retirer l'image : le reglage reprend son nombre", r.CStr());
		Verifie(d.Executer("exposer mur colonnes non", r), "retirer des reglages de la matiere", r.CStr());
		NkTexLireExposes(g, ex);
		Verifie(ex.Size() == 1u, "un seul reste");
		// les refus
		static const char *const kNon[] = {"prise mur sens", "prise mur inconnu", "prise sortie relief", "prise mur joint 0 9", "prise mur joint 1", "exposer mur inconnu", "prise", "relier mur -> mur.joint"};
		for (const char *c : kNon) {
			const NkString avant = Texte(d);
			Verifie(!d.Executer(c, r) && r.Size() > 10u && Texte(d) == avant, "refus motive, rien ne bouge", c);
		}
		Verifie(d.ExecuterTexte("prise mur joint\nprise mur decalage\nprise mur adouci", r) == 0u && !d.Executer("prise mur graine", r2), "trois images au plus sur un noeud", (r + r2).CStr());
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
				const NkTexNature *const ta = NkTexTrouveNature(a->type.CStr()), *const tb = NkTexTrouveNature(b->type.CStr());
				const float32 ha = ta ? NkTexHauteurNoeud(*ta) : 0.f, hb = tb ? NkTexHauteurNoeud(*tb) : 0.f;
				const bool x = a->x < b->x + NK_TEX_NOEUD_LARGE && b->x < a->x + NK_TEX_NOEUD_LARGE;
				n += x && a->y < b->y + hb && b->y < a->y + ha ? 1u : 0u;
			}
		return n;
	}
	/// Les noeuds portent leurs reglages, donc ils sont plus hauts : rangees, aucune matiere ne les superpose ; et un fichier
	/// range a l'ancien pas (230 x 250) s'ecarte a l'ouverture sans changer d'ordre ni d'image.
	void Places() {
		uint32 serrees = 0;
		for (uint32 m = 0; m < NkTexModeleCount(); ++m) {
			const char *const cle = NkTexModeleAt(m).cle;
			NkTexDocument d;
			NkString rep;
			if (!d.Executer((NkString("modele ") + NkString(cle)).CStr(), rep))
				continue;
			Verifie(Touchent(d.Graphe()) == 0u, "places : une matiere rangee ne superpose aucun noeud", cle);
			// l'ancien rangement, rejoue par colonne
			NkVector<float32> xs, ys;
			const graph::NkNodeGraph &g = d.Graphe();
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
				const float32 col = math::NkFloor(n->x / (NK_TEX_NOEUD_LARGE + 70.f) + 0.5f);
				vieux = vieux + NkString("placer ") + n->label + NkString(" ") + NkTexEcrireNombre(col * 230.f) + NkString(" ") + NkTexEcrireNombre((float32)rang * 250.f) + NkString("\n");
			}
			NkString e;
			(void)d.ExecuterTexte(vieux.CStr(), e);
			const uint32 avant = Touchent(g);
			const uint64 image = d.Version();
			const bool bouge = d.Desserrer();
			serrees += avant ? 1u : 0u;
			Verifie(Touchent(g) == 0u && d.Version() == image, "places : un fichier d'avant s'ecarte a l'ouverture", cle);
			Verifie(!avant || bouge, "places : un fichier serre a bouge", cle);
			Verifie(!d.Desserrer(), "places : une seconde ouverture ne bouge plus rien", cle);
		}
		Verifie(serrees > 5u, "places : l'ancien pas superposait bien des noeuds (sinon ce temoin ne dit rien)");
	}

	void Catalogue() {
		for (uint32 i = 0; i < NkTexNatureCount(); ++i) {
			const NkTexNature &n = NkTexNatureAt(i);
			uint32 q[3];
			const uint32 c = NkTexPrincipaux(n, q), vus = NkTexReglagesVus(n);
			bool texte = false;
			for (uint32 k = 0; k < n.nReglages; ++k) {
				texte = texte || n.reglages[k].genre == NkTexGenre::NK_TEXTE;
				Verifie(n.TrouveEntree(n.reglages[k].nom) < 0, "un reglage et une entree du meme nom", n.cle);
				Verifie(n.reglages[k].aide && n.reglages[k].aide[0], "un reglage sans aide", n.cle);
			}
			Verifie(c <= 3u && (c || !vus || texte), "les reglages montres sur le noeud", n.cle);
			for (uint32 k = 0; k < c; ++k)
				Verifie(q[k] < n.nReglages && !n.reglages[q[k]].calque, "un principal qu'on voit", n.cle);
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
