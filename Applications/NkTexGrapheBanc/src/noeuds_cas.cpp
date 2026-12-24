// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// LES NOEUDS DES FAMILLES (16/12/2026), un par un. Pour chacun :
//   - des valeurs recalculees A PART du moteur (noeuds_attendus.inl, ecrit par attendus.py) ;
//   - chaque sortie reste entre 0 et 1, n'est pas un aplat, et se raccorde dans les deux sens ;
//   - a deux tailles d'image, la meme matiere (aucune longueur en pixels) ;
//   - une aide, des synonymes et des reglages dont le depart est dans ses bornes.
// CONTRE-EPREUVE : sans repli au bord (NkTexMutationNonPeriodic), les motifs a cases doivent se voir rouges.

#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h"
#include "NKTexture/NkTexWorkshop.h"
#include "NKTexture/NkTexDocument.h"
#include "ia.h"
#include <cstdio>
#include <cstdlib>
#include <ctime>

using namespace nkentseu;
using namespace nkentseu::textures;

namespace {
	uint32 sCas = 0, sRouges = 0;

	void Verifie(bool ok, const char *nom, const char *detail = "") {
		++sCas;
		if (ok)
			return;
		++sRouges;
		NkPrintfOutput("ROUGE noeuds : %s : %s\n", nom, detail);
	}

	struct Attendu {
			const char *cle, *lignes;
			int32 x, y;
			uint32 sortie;
			float32 v;
	};
	const Attendu kAttendus[] = {
#include "noeuds_attendus.inl"
#include "noeuds_attendus2.inl"
	};

	/// L'image d'une sortie de `t`, calculee a `taille`.
	bool Image(const char *lignes, int32 taille, uint32 sortie, NkTexImage &im, NkString &r) {
		NkTexDocument d;
		NkTexMaps c;
		if (d.ExecuteText(lignes, r, true) != 0u || !d.Compute(taille, c, &r, true))
			return false;
		const NkTexImage *const i = d.evaluator.ImageOf(d.FindNode("t"), sortie);
		if (i)
			im = *i;
		return i != nullptr;
	}
	/// La meme, pour un noeud qui a BESOIN d'une entree : dans son exemple du catalogue.
	bool ImageExemple(const NkTexKind &n, int32 taille, uint32 sortie, NkTexImage &im, NkString &r) {
		NkTexDocument d;
		NkTexMaps c;
		graph::NkNodeId id = graph::NK_NODE_INVALID;
		if (!NkTexKindExample(n, d, id) || !d.Compute(taille, c, &r, true))
			return false;
		const NkTexImage *const i = d.evaluator.ImageOf(id, sortie);
		if (i)
			im = *i;
		return i != nullptr;
	}
	const char *const kRefaits[] = {"maille", "cannes", "ecailles", "grillage", "pagne", "cailloux", "frise"};
	/// Des commandes, puis la hauteur du noeud « refait » (ou sa premiere sortie).
	bool Rendu(const char *l, int32 taille, NkTexImage &im, NkString &r) {
		NkTexDocument d;
		NkTexMaps c;
		if (!l || d.ExecuteText(l, r, true) != 0u || !d.Compute(taille, c, &r, true))
			return false;
		const graph::NkNodeId id = d.FindNode("refait");
		const graph::NkNode *const n = d.Graph().Find(id);
		const NkTexKind *const t = n ? NkTexFindKind(n->type.CStr()) : nullptr;
		const int32 s = t ? t->FindOutput("hauteur") : -1;
		const NkTexImage *const i = d.evaluator.ImageOf(id, s < 0 ? 0u : (uint32)s);
		if (i)
			im = *i;
		return i != nullptr;
	}
	/// Un motif pret refait avec les elements de base (NkTexHowItIsMade).
	bool Refait(const char *cle, int32 taille, NkTexImage &im, NkString &r) {
		return Rendu(NkTexHowItIsMade(cle), taille, im, r);
	}
	/// Le saut au bord, compare au plus grand saut d'une colonne (ou d'une rangee) a sa voisine : un motif fait de cases
	/// saute aussi dedans, et c'est juste. Au-dela de 1 : le bord saute plus que tout le reste, une couture.
	float32 Couture(const NkTexImage &im) {
		float32 pire = 0.f;
		for (int32 sens = 0; sens < 2; ++sens) {
			float64 bord = 0.0, haut = 0.0;
			const int32 n = sens ? im.h : im.w, m = sens ? im.w : im.h;
			for (int32 a = 0; a < n; ++a) {
				float64 s = 0.0;
				for (int32 b = 0; b < m; ++b) {
					const int32 c = (a + 1) % n;
					const float32 d = sens ? im.Gray(b, a) - im.Gray(b, c) : im.Gray(a, b) - im.Gray(c, b);
					s += d < 0.f ? -d : d;
				}
				if (a + 1 == n)
					bord = s;
				else
					haut = s > haut ? s : haut;
			}
			const float32 q = (float32)((bord + 0.004 * m) / (haut + 0.004 * m));
			pire = q > pire ? q : pire;
		}
		return pire;
	}
	float32 Moyenne(const NkTexImage &im) {
		float64 s = 0.0;
		for (usize i = 0; i < im.px.Size(); ++i)
			s += im.px[i];
		return im.px.Size() ? (float32)(s / (float64)im.px.Size()) : 0.f;
	}
} // namespace

unsigned BancNoeuds(unsigned *cas) {
	char b[300];
	NkString r;
	// 1. les valeurs recalculees a part
	const Attendu *avant = nullptr;
	NkTexImage im;
	for (const Attendu &a : kAttendus) {
		if (!avant || !(NkString(avant->lignes) == NkString(a.lignes)) || avant->sortie != a.sortie)
			Verifie(Image(a.lignes, 256, a.sortie, im, r), "se calcule", a.lignes);
		avant = &a;
		const float32 v = im.Valid() ? im.Gray(a.x, a.y) : -1.f, d = v - a.v;
		NkSnprintf(b, sizeof(b), "%s, sortie %u en %d %d : %.5f au lieu de %.5f", a.lignes, a.sortie, (int)a.x, (int)a.y, (double)v, (double)a.v);
		Verifie(d < 0.006f && d > -0.006f, "valeur recalculee a part", b);
	}
	// 2. chaque noeud, a ses valeurs de depart
	uint32 familles = 0, coutures = 0;
	for (uint32 i = 0; i < NkTexKindCount(); ++i) {
		const NkTexKind &n = NkTexKindAt(i);
		if (!n.calc)
			continue;
		++familles;
		bool prouve = false;
		for (const Attendu &a : kAttendus)
			prouve = prouve || NkString(a.cle) == NkString(n.key);
		Verifie(prouve, "des valeurs recalculees a part existent pour ce noeud", n.key);
		Verifie(n.help && n.help[0] && n.synonyms && n.synonyms[0] && n.nOutputs > 0u, "une aide, des synonymes, une sortie", n.key);
		for (uint32 k = 0; k < n.nSettings; ++k) {
			const NkTexSetting &q = n.settings[k];
			const bool nombre = q.category == NkTexCategory::NK_TexCategory_Real || q.category == NkTexCategory::NK_TexCategory_Integer;
			NkSnprintf(b, sizeof(b), "%s.%s", n.key, q.name);
			Verifie(q.help && q.help[0] && (!nombre || (q.minimum < q.maximum && q.fallback >= q.minimum && q.fallback <= q.maximum)), "un reglage complet", b);
		}
		NkString l("ajouter ");
		l = l + NkString(n.key) + NkString(" t");
		bool besoin = false; // une entree qui n'est pas facultative : seul, il ne rend qu'un aplat
		for (uint32 k = 0; k < n.nInputs; ++k)
			besoin = besoin || !n.inputs[k].optional;
		auto Rendre = [&](int32 taille, uint32 s, NkTexImage &im) { return besoin ? ImageExemple(n, taille, s, im, r) : Image(l.CStr(), taille, s, im, r); };
		for (uint32 s = 0; s < n.nOutputs; ++s) {
			NkTexImage petit, grand;
			const bool ok = Rendre(256, s, grand) && Rendre(128, s, petit);
			float32 bas = 1e9f, haut = -1e9f;
			bool fini = true;
			for (usize q = 0; q < grand.px.Size(); ++q) {
				const float32 v = grand.px[q];
				fini = fini && v == v && v < 1e6f && v > -1e6f;
				bas = v < bas ? v : bas;
				haut = v > haut ? v : haut;
			}
			NkSnprintf(b, sizeof(b), "%s.%s : de %.3f a %.3f", n.key, n.outputs[s].name, (double)bas, (double)haut);
			Verifie(ok && fini && bas >= -1e-4f && haut <= 1.0001f && haut - bas > 0.2f, "entre 0 et 1, et pas un aplat", b);
			const float32 c = ok ? Couture(grand) : 99.f, ecart = ok ? Moyenne(grand) - Moyenne(petit) : 99.f;
			NkSnprintf(b, sizeof(b), "%s.%s : %.2f", n.key, n.outputs[s].name, (double)c);
			Verifie(c < 1.25f, "raccord sans couture", b);
			NkSnprintf(b, sizeof(b), "%s.%s : moyenne decalee de %.3f", n.key, n.outputs[s].name, (double)ecart);
			Verifie(ecart < 0.03f && ecart > -0.03f, "la meme matiere a 128 et a 256 points", b);
			if (!s) { // la contre-epreuve, sur la premiere sortie
				NkTexMutationNonPeriodic(true);
				if (Rendre(256, 0, grand) && Couture(grand) >= 1.25f)
					++coutures;
				NkTexMutationNonPeriodic(false);
			}
		}
	}
	// 2 bis. « comment c'est fait » : chaque motif refait se calcule, montre quelque chose et se raccorde
	for (const char *cle : kRefaits) {
		const bool ok = Refait(cle, 256, im, r);
		float32 bas = 1e9f, haut = -1e9f;
		for (usize q = 0; ok && q < im.px.Size(); ++q) {
			bas = im.px[q] < bas ? im.px[q] : bas;
			haut = im.px[q] > haut ? im.px[q] : haut;
		}
		NkSnprintf(b, sizeof(b), "%s : de %.3f a %.3f, couture %.2f %s", cle, (double)bas, (double)haut, ok ? (double)Couture(im) : 99.0, r.CStr());
		Verifie(ok && haut - bas > 0.4f && Couture(im) < 1.25f, "un motif refait avec les elements de base", b);
	}
	// 2 ter. un semeur dont la taille lit un gris uni vaut le meme semeur regle a la main, a l'octet
	{
		NkTexImage x, y;
		const bool ok = Image("ajouter semeur t\najouter valeur g valeur=0.5\nprise t taille 0.2 1.2\nrelier g -> t.taille", 256, 0, x, r) && Image("ajouter semeur t taille=0.7", 256, 0, y, r);
		float32 pire = ok ? 0.f : 9.f;
		for (usize q = 0; ok && q < x.px.Size(); ++q) {
			const float32 d = x.px[q] - y.px[q];
			pire = d > pire ? d : -d > pire ? -d : pire;
		}
		Verifie(pire < 1e-4f, "une image unie sur un reglage vaut ce nombre", r.CStr());
	}
	// 2 quater. la commande « refaire » : deux fois de suite (des noms libres), un cran d'annulation chacune, puis un refus clair
	{
		NkTexDocument d;
		NkString a, z;
		bool ok = d.ExecuteText("ajouter maille tricot\nrelier tricot.hauteur -> sortie.hauteur", r, true) == 0u;
		d.Write(a, true);
		ok = ok && d.Execute("refaire tricot", r) && d.Execute("refaire tricot", r) && d.FindNode("refait") != graph::NK_NODE_INVALID && d.FindNode("refait_2") != graph::NK_NODE_INVALID && d.FindNode("tricot") != graph::NK_NODE_INVALID;
		ok = ok && d.Execute("annuler", z) && d.FindNode("refait_2") == graph::NK_NODE_INVALID && d.Execute("annuler", z);
		d.Write(z, true);
		Verifie(ok && a == z, "refaire un motif a cote, puis annuler", r.CStr());
		Verifie(!d.Execute("refaire sortie", r) && !r.Empty(), "un noeud sans recette est refuse avec sa raison", r.CStr());
	}
	// 2 quinquies. les matieres du 16/12 : sans couture ; une feuille est decoupee (du plein ET du vide), les autres ne disent rien
	{
		bool depuis = false;
		for (uint32 i = 0; i < NkTexPresetCount(); ++i) {
			const NkString cle(NkTexPresetAt(i).key);
			depuis = depuis || cle == NkString("pagne_tisse");
			NkTexDocument d;
			NkTexMaps c;
			const bool ok = d.Read(NkTexPresetAt(i).text, &r) && d.Compute(depuis ? 256 : 64, c, &r), feuille = cle.StartsWith("feuille_");
			float32 bas = 1.f, haut = 0.f;
			for (usize q = 0; q < c.opacity.px.Size(); ++q) {
				bas = c.opacity.px[q] < bas ? c.opacity.px[q] : bas;
				haut = c.opacity.px[q] > haut ? c.opacity.px[q] : haut;
			}
			NkSnprintf(b, sizeof(b), "%s : couleur %.2f, hauteur %.2f, opacite %d de %.2f a %.2f %s", cle.CStr(), ok ? (double)Couture(c.color) : 99.0, ok ? (double)Couture(c.height) : 99.0, (int)c.opacity.Valid(), (double)bas, (double)haut, r.CStr());
			if (depuis)
				Verifie(ok && Couture(c.color) < 1.25f && Couture(c.height) < 1.25f, "une matiere neuve, sans couture", b);
			Verifie(ok && c.opacity.Valid() == feuille && (!feuille || (bas < 0.01f && haut > 0.99f)), "l'opacite : les feuilles seulement", b);
		}
	}
	// 3. un fichier plus recent que l'application : ce qu'elle ne connait pas se garde, et se recrit
	{
		NkTexDocument d, e;
		NkString lu, relu;
		const bool ok = d.Read("ajouter pavage p colonnes=5 brillance_du_futur=0.7 mode_du_futur=\"deux mots\"\nrelier p.masque -> sortie.hauteur\n", &r);
		d.Write(lu, true);
		Verifie(ok && lu.Find("brillance_du_futur=") != NkString::npos && lu.Find("deux mots") != NkString::npos, "un reglage inconnu survit a la relecture", (r + NkString(" | ") + lu).CStr());
		const bool ok2 = e.Read(lu.CStr(), &r);
		e.Write(relu, true);
		Verifie(ok2 && relu == lu, "relu et recrit deux fois : le meme texte", relu.CStr());
		Verifie(!d.Execute("regler p brillance_du_futur=0.2", r), "tape a la main, il reste refuse", r.CStr());
	}
	NkSnprintf(b, sizeof(b), "%u noeuds de famille, %u coutures vues sans repli", familles, coutures);
	Verifie(familles >= 20u, "les familles sont au catalogue", b);
	Verifie(coutures >= 5u, "contre-epreuve : sans repli, la couture se voit", b);
	NkPrintfOutput("%s\n", b);
	if (cas)
		*cas = sCas;
	return sRouges;
}

/// --motifs <fichier> <dossier> : des graphes ecrits a la main, separes par des lignes « ## nom » ; pour chacun, l'image du
/// noeud « refait » (sa hauteur s'il en a une). Pour les planches : on change un reglage et on regarde, sans reconstruire.
int BancMotifs(const char *fichier, const char *dossier) {
	FILE *const f = std::fopen(fichier, "rb");
	if (!f)
		return 1;
	NkString tout;
	for (int c = std::fgetc(f); c != EOF; c = std::fgetc(f))
		if (c != '\r')
			tout.Append((char)c);
	std::fclose(f);
	int rates = 0;
	for (const char *p = tout.CStr(); *p;) {
		NkString nom, lignes, r;
		for (; *p == '#' || *p == ' '; ++p) {
		}
		for (; *p && *p != '\n'; ++p)
			nom.Append(*p);
		while (*p && !(p[0] == '\n' && p[1] == '#'))
			lignes.Append(*p++);
		if (*p)
			++p;
		NkTexImage im;
		const bool ok = Rendu(lignes.CStr(), 384, im, r) && NkTexWritePNG(im, (NkString(dossier) + NkString("/") + nom + NkString(".png")).CStr(), im.channels >= 3);
		NkPrintfOutput("%s : %s couture %.2f\n", nom.CStr(), ok ? "ok" : r.CStr(), ok ? (double)Couture(im) : 99.0);
		rates += ok ? 0 : 1;
	}
	return rates;
}

/// --matieres <fichier | bibliotheque> <dossier> [nom...] : des matieres entieres, ecrites a la main (lignes « ## nom ») ou
/// prises dans la bibliotheque ; pour chacune, la boule et la matiere posee a plat, eclairees.
int BancMatieres(int argc, char **argv) {
	NkString tout;
	if (NkString(argv[2]) == NkString("bibliotheque")) {
		for (uint32 i = 0; i < NkTexPresetCount(); ++i)
			tout = tout + NkString("## ") + NkString(NkTexPresetAt(i).key) + NkString("\n") + NkString(NkTexPresetAt(i).text) + NkString("\n");
	} else {
		FILE *const f = std::fopen(argv[2], "rb");
		if (!f)
			return 1;
		for (int c = std::fgetc(f); c != EOF; c = std::fgetc(f))
			if (c != '\r')
				tout.Append((char)c);
		std::fclose(f);
	}
	int rates = 0;
	for (const char *p = tout.CStr(); *p;) {
		NkString nom, lignes, r;
		while (*p == '#' || *p == ' ')
			++p;
		for (; *p && *p != '\n'; ++p)
			nom.Append(*p);
		while (*p && !(p[0] == '\n' && p[1] == '#'))
			lignes.Append(*p++);
		if (*p)
			++p;
		bool voulu = argc < 5;
		for (int k = 4; k < argc; ++k)
			voulu = voulu || NkString(argv[k]) == nom;
		if (!voulu)
			continue;
		NkTexDocument d;
		NkTexMaps c;
		NkTexImage im;
		const bool lu = d.Read(lignes.CStr(), &r) && d.Compute(1024, c, &r);
		const NkString base = NkString(argv[3]) + NkString("/") + nom;
		const bool ok = lu && NkTexSphere(c, 640, 2.f, im) && NkTexWritePNG(im, (base + NkString("_boule.png")).CStr(), true) && NkTexFlat(c, 1024, 1.f, im) &&
						NkTexWritePNG(im, (base + NkString("_plat.png")).CStr(), true) && NkTexRepeat(c.color, 640, 2, im) && NkTexWritePNG(im, (base + NkString("_2x2.png")).CStr(), true);
		NkPrintfOutput("%s : %s couture couleur %.2f hauteur %.2f\n", nom.CStr(), ok ? "ok" : r.CStr(), lu ? (double)Couture(c.color) : 99.0, lu ? (double)Couture(c.height) : 99.0);
		if (lu && std::getenv("NK_TEX_TEMPS")) { // le temps d'un calcul entier, a froid (clock : le temps du mur, sous Windows)
			for (const int32 taille : {512, 1024, 2048}) {
				d.evaluator.Forget();
				const std::clock_t t0 = std::clock();
				d.Compute(taille, c, &r);
				NkPrintfOutput("  %s en %d : %.2f s\n", nom.CStr(), (int)taille, (double)(std::clock() - t0) / CLOCKS_PER_SEC);
			}
		}
		rates += ok ? 0 : 1;
	}
	return rates;
}

/// --noeuds <dossier> [cle...] : l'image de chaque noeud de famille (toutes ses sorties), pour les planches.
int BancNoeudsImages(int argc, char **argv) {
	int rates = 0;
	for (uint32 i = 0; i < NkTexKindCount(); ++i) {
		const NkTexKind &n = NkTexKindAt(i);
		bool voulu = argc < 4 && n.calc != nullptr;
		for (int k = 3; k < argc; ++k)
			voulu = voulu || NkString(argv[k]) == NkString(n.key);
		if (!voulu)
			continue;
		NkTexDocument d;
		NkTexMaps c;
		graph::NkNodeId id = graph::NK_NODE_INVALID;
		NkString r;
		if (!NkTexKindExample(n, d, id) || !d.Compute(384, c, &r, true)) {
			++rates;
			continue;
		}
		for (uint32 s = 0; s < n.nOutputs; ++s)
			if (const NkTexImage *const im = d.evaluator.ImageOf(id, s)) {
				const NkString f = NkString(argv[2]) + NkString("/") + NkString(n.key) + NkString(".") + NkString(n.outputs[s].name) + NkString(".png");
				if (!NkTexWritePNG(*im, f.CStr(), im->channels >= 3))
					++rates;
			}
	}
	for (const char *cle : kRefaits) { // « comment c'est fait »
		NkTexImage im;
		NkString r;
		if (argc >= 4)
			break;
		if (!Refait(cle, 384, im, r) || !NkTexWritePNG(im, (NkString(argv[2]) + NkString("/") + NkString(cle) + NkString(".refait.png")).CStr(), false))
			++rates;
	}
	NkPrintfOutput("%d images manquees\n", rates);
	return rates;
}
