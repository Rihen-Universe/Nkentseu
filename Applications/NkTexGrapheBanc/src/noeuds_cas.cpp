// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// LES NOEUDS DES FAMILLES (16/12/2026), un par un. Pour chacun :
//   - des valeurs recalculees A PART du moteur (noeuds_attendus.inl, ecrit par attendus.py) ;
//   - chaque sortie reste entre 0 et 1, n'est pas un aplat, et se raccorde dans les deux sens ;
//   - a deux tailles d'image, la meme matiere (aucune longueur en pixels) ;
//   - une aide, des synonymes et des reglages dont le depart est dans ses bornes.
// CONTRE-EPREUVE : sans repli au bord (NkTexMutationNonPeriodique), les motifs a cases doivent se voir rouges.

#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkSortie.h"
#include "NKTexture/NkTexAtelier.h"
#include "NKTexture/NkTexDocument.h"
#include "ia.h"

using namespace nkentseu;
using namespace nkentseu::textures;

namespace {
	uint32 sCas = 0, sRouges = 0;

	void Verifie(bool ok, const char *nom, const char *detail = "") {
		++sCas;
		if (ok)
			return;
		++sRouges;
		NkPrintfSortie("ROUGE noeuds : %s : %s\n", nom, detail);
	}

	struct Attendu {
			const char *cle, *lignes;
			int32 x, y;
			uint32 sortie;
			float32 v;
	};
	const Attendu kAttendus[] = {
#include "noeuds_attendus.inl"
	};

	/// L'image d'une sortie de `t`, calculee a `taille`.
	bool Image(const char *lignes, int32 taille, uint32 sortie, NkTexImage &im, NkString &r) {
		NkTexDocument d;
		NkTexCartes c;
		if (d.ExecuterTexte(lignes, r, true) != 0u || !d.Calculer(taille, c, &r, true))
			return false;
		const NkTexImage *const i = d.calcul.ImageDe(d.Trouve("t"), sortie);
		if (i)
			im = *i;
		return i != nullptr;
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
					const float32 d = sens ? im.Gris(b, a) - im.Gris(b, c) : im.Gris(a, b) - im.Gris(c, b);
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
		const float32 v = im.Valide() ? im.Gris(a.x, a.y) : -1.f, d = v - a.v;
		NkSnprintf(b, sizeof(b), "%s, sortie %u en %d %d : %.5f au lieu de %.5f", a.lignes, a.sortie, (int)a.x, (int)a.y, (double)v, (double)a.v);
		Verifie(d < 0.006f && d > -0.006f, "valeur recalculee a part", b);
	}
	// 2. chaque noeud, a ses valeurs de depart
	uint32 familles = 0, coutures = 0;
	for (uint32 i = 0; i < NkTexNatureCount(); ++i) {
		const NkTexNature &n = NkTexNatureAt(i);
		if (!n.calcul)
			continue;
		++familles;
		bool prouve = false;
		for (const Attendu &a : kAttendus)
			prouve = prouve || NkString(a.cle) == NkString(n.cle);
		Verifie(prouve, "des valeurs recalculees a part existent pour ce noeud", n.cle);
		Verifie(n.aide && n.aide[0] && n.synonymes && n.synonymes[0] && n.nSorties > 0u, "une aide, des synonymes, une sortie", n.cle);
		for (uint32 k = 0; k < n.nReglages; ++k) {
			const NkTexReglage &q = n.reglages[k];
			const bool nombre = q.genre == NkTexGenre::NK_REEL || q.genre == NkTexGenre::NK_ENTIER;
			NkSnprintf(b, sizeof(b), "%s.%s", n.cle, q.nom);
			Verifie(q.aide && q.aide[0] && (!nombre || (q.mini < q.maxi && q.defaut >= q.mini && q.defaut <= q.maxi)), "un reglage complet", b);
		}
		NkString l("ajouter ");
		l = l + NkString(n.cle) + NkString(" t");
		for (uint32 s = 0; s < n.nSorties; ++s) {
			NkTexImage petit, grand;
			const bool ok = Image(l.CStr(), 256, s, grand, r) && Image(l.CStr(), 128, s, petit, r);
			float32 bas = 1e9f, haut = -1e9f;
			bool fini = true;
			for (usize q = 0; q < grand.px.Size(); ++q) {
				const float32 v = grand.px[q];
				fini = fini && v == v && v < 1e6f && v > -1e6f;
				bas = v < bas ? v : bas;
				haut = v > haut ? v : haut;
			}
			NkSnprintf(b, sizeof(b), "%s.%s : de %.3f a %.3f", n.cle, n.sorties[s].nom, (double)bas, (double)haut);
			Verifie(ok && fini && bas >= -1e-4f && haut <= 1.0001f && haut - bas > 0.2f, "entre 0 et 1, et pas un aplat", b);
			const float32 c = ok ? Couture(grand) : 99.f, ecart = ok ? Moyenne(grand) - Moyenne(petit) : 99.f;
			NkSnprintf(b, sizeof(b), "%s.%s : %.2f", n.cle, n.sorties[s].nom, (double)c);
			Verifie(c < 1.25f, "raccord sans couture", b);
			NkSnprintf(b, sizeof(b), "%s.%s : moyenne decalee de %.3f", n.cle, n.sorties[s].nom, (double)ecart);
			Verifie(ecart < 0.03f && ecart > -0.03f, "la meme matiere a 128 et a 256 points", b);
			if (!s) { // la contre-epreuve, sur la premiere sortie
				NkTexMutationNonPeriodique(true);
				if (Image(l.CStr(), 256, 0, grand, r) && Couture(grand) >= 1.25f)
					++coutures;
				NkTexMutationNonPeriodique(false);
			}
		}
	}
	// 3. un fichier plus recent que l'application : ce qu'elle ne connait pas se garde, et se recrit
	{
		NkTexDocument d, e;
		NkString lu, relu;
		const bool ok = d.Lire("ajouter pavage p colonnes=5 brillance_du_futur=0.7 mode_du_futur=\"deux mots\"\nrelier p.masque -> sortie.hauteur\n", &r);
		d.Ecrire(lu, true);
		Verifie(ok && lu.Find("brillance_du_futur=") != NkString::npos && lu.Find("deux mots") != NkString::npos, "un reglage inconnu survit a la relecture", (r + NkString(" | ") + lu).CStr());
		const bool ok2 = e.Lire(lu.CStr(), &r);
		e.Ecrire(relu, true);
		Verifie(ok2 && relu == lu, "relu et recrit deux fois : le meme texte", relu.CStr());
		Verifie(!d.Executer("regler p brillance_du_futur=0.2", r), "tape a la main, il reste refuse", r.CStr());
	}
	NkSnprintf(b, sizeof(b), "%u noeuds de famille, %u coutures vues sans repli", familles, coutures);
	Verifie(familles >= 20u, "les familles sont au catalogue", b);
	Verifie(coutures >= 5u, "contre-epreuve : sans repli, la couture se voit", b);
	NkPrintfSortie("%s\n", b);
	if (cas)
		*cas = sCas;
	return sRouges;
}

/// --noeuds <dossier> [cle...] : l'image de chaque noeud de famille (toutes ses sorties), pour les planches.
int BancNoeudsImages(int argc, char **argv) {
	int rates = 0;
	for (uint32 i = 0; i < NkTexNatureCount(); ++i) {
		const NkTexNature &n = NkTexNatureAt(i);
		bool voulu = argc < 4 && n.calcul != nullptr;
		for (int k = 3; k < argc; ++k)
			voulu = voulu || NkString(argv[k]) == NkString(n.cle);
		if (!voulu)
			continue;
		NkTexDocument d;
		NkTexCartes c;
		graph::NkNodeId id = graph::NK_NODE_INVALID;
		NkString r;
		if (!NkTexNatureExemple(n, d, id) || !d.Calculer(384, c, &r, true)) {
			++rates;
			continue;
		}
		for (uint32 s = 0; s < n.nSorties; ++s)
			if (const NkTexImage *const im = d.calcul.ImageDe(id, s)) {
				const NkString f = NkString(argv[2]) + NkString("/") + NkString(n.cle) + NkString(".") + NkString(n.sorties[s].nom) + NkString(".png");
				if (!NkTexEcrirePNG(*im, f.CStr(), im->canaux >= 3))
					++rates;
			}
	}
	NkPrintfSortie("%d images manquees\n", rates);
	return rates;
}
