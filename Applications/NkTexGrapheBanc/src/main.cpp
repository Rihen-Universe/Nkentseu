// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Applications/NkTexGrapheBanc/src/main.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// LE BANC DES TEXTURES NODALES (NkTexGraphe, NkTexDocument, NkTexModeles), sans carte
// graphique. Code de sortie : le nombre d'echecs.
//   NkTexGrapheBanc                 tous les cas
//   NkTexGrapheBanc --mutation      contre-epreuve : bruits non periodiques (doit rougir)
//   NkTexGrapheBanc --planches <d>  ecrit la couleur de chaque modele en PNG dans <d>

#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkSortie.h"
#include "NKTexture/NkTexDocument.h"

using namespace nkentseu;
using namespace nkentseu::textures;

static uint32 sCas = 0, sRouges = 0;

static void Dire(const char *s) {
	NkFputs(s, NkFlux::Sortie);
	NkFputs("\n", NkFlux::Sortie);
}
static void Verifie(bool ok, const char *nom, const char *detail = "") {
	++sCas;
	sRouges += ok ? 0u : 1u;
	if (!ok) {
		NkFputs("ROUGE ", NkFlux::Sortie);
		NkFputs(nom, NkFlux::Sortie);
		NkFputs(" : ", NkFlux::Sortie);
		Dire(detail);
	}
}
static bool Contient(const NkString &s, const char *m) {
	for (const char *p = s.CStr(); *p; ++p) {
		const char *a = p, *b = m;
		while (*b && *a == *b) {
			++a;
			++b;
		}
		if (!*b)
			return true;
	}
	return false;
}
/// La valeur d'un noeud « t » au pixel (x, y), en 16 x 16 ou plus, contre la main.
static void Valeur(const char *nom, const char *texte, int32 taille, int32 x, int32 y, int32 canal, float32 attendu, uint32 sortie = 0, float32 tol = 1e-4f) {
	NkTexDocument d;
	NkString r;
	char b[400];
	if (d.ExecuterTexte(texte, r)) {
		Verifie(false, nom, r.CStr());
		return;
	}
	NkTexCartes c;
	const bool ok = d.Calculer(taille, c, &r, true);
	const NkTexImage *im = ok ? d.calcul.ImageDe(d.Trouve("t"), sortie) : nullptr;
	const float32 v = im ? im->Canal(x, y, canal) : -999.f;
	NkSnprintf(b, sizeof(b), "attendu %.5f, lu %.5f %s", (double)attendu, (double)v, r.CStr());
	Verifie(im && v - attendu < tol && attendu - v < tol, nom, b);
}
static void Refus(const char *preparation, const char *ligne, const char *raison) {
	NkTexDocument d;
	NkString r, avant, apres;
	d.ExecuterTexte(preparation, r);
	d.Ecrire(avant);
	const uint32 crans = d.NbAnnuler();
	const bool ok = d.Executer(ligne, r);
	d.Ecrire(apres);
	NkString det(ligne);
	det.Append(" => ");
	det.Append(r);
	Verifie(!ok && Contient(r, raison) && avant == apres && d.NbAnnuler() == crans, "refus motive, sans rien changer", det.CStr());
}

int main(int argc, char **argv) {
	if (argc > 1 && NkString(argv[1]) == NkString("--mutation"))
		NkTexMutationNonPeriodique(true);
	if (argc > 2 && NkString(argv[1]) == NkString("--planches")) {
		for (uint32 i = 0; i < NkTexModeleCount(); ++i) {
			NkTexDocument d;
			NkString r, cmd("modele ");
			cmd.Append(NkTexModeleAt(i).cle);
			d.Executer(cmd.CStr(), r);
			if (!d.Exporter(argv[2], 1024, r))
				++sRouges;
			Dire(r.CStr());
		}
		return (int)sRouges;
	}

	// ── 1. CHAQUE NOEUD, CONTRE UNE VALEUR CALCULEE A LA MAIN ────────────────
	Valeur("valeur", "ajouter valeur t valeur=0.25", 16, 3, 3, 0, 0.25f);
	Valeur("uniforme sRGB 128 -> lineaire", "ajouter uniforme t couleur=#800000", 16, 0, 0, 0, 0.215861f);
	Valeur("damier case 0", "ajouter damier t colonnes=2 rangees=2", 16, 2, 2, 0, 0.f);
	Valeur("damier case 1", "ajouter damier t colonnes=2 rangees=2", 16, 10, 2, 0, 1.f);
	// pixel 3 sur 16 : u = 3,5/16 = 0,21875
	Valeur("degrade horizontal", "ajouter degrade t forme=horizontal", 16, 3, 0, 0, 0.21875f);
	Valeur("degrade miroir", "ajouter degrade t forme=miroir_x", 16, 3, 0, 0, 0.4375f);
	Valeur("onde scie", "ajouter onde t repeter_x=2 profil=scie", 16, 3, 0, 0, 0.4375f);
	Valeur("onde triangle", "ajouter onde t repeter_x=2 profil=triangle", 16, 3, 0, 0, 0.875f);
	Valeur("onde ondulee par son champ", "ajouter valeur c valeur=0.5\najouter onde t repeter_x=0 ondulation=0.5 profil=scie\nrelier c -> t.champ", 16, 3, 0, 0, 0.25f);
	// carre de cote 0,5 : le pixel 8 (u = 0,53125) est a 0,125 du centre, profil 0,875
	Valeur("forme carre, profil", "ajouter forme t genre=carre taille=0.5", 16, 8, 8, 0, 0.875f, 1);
	Valeur("forme disque, dehors", "ajouter forme t genre=disque taille=0.5", 16, 0, 0, 0, 0.f);
	Valeur("forme anneau, trou", "ajouter forme t genre=anneau taille=1 creux=0.5", 64, 32, 32, 0, 0.f);
	Valeur("briques, coeur", "ajouter briques t colonnes=2 rangees=2 joint=0.1 adouci=0.01", 16, 3, 3, 0, 1.f);
	Valeur("briques, joint", "ajouter briques t colonnes=2 rangees=2 joint=0.1 adouci=0.01", 16, 0, 3, 0, 0.f);
	Valeur("niveaux", "ajouter valeur v valeur=0.5\najouter niveaux t noir=0.25 blanc=0.75 gamma=2 sortie_haut=0.5\nrelier v -> t", 16, 1, 1, 0, 0.353553f);
	Valeur("seuil au milieu", "ajouter seuil t bas=0 haut=1 entree=0.25", 16, 1, 1, 0, 0.15625f);
	Valeur("rampe a mi-chemin", "ajouter rampe t arrets=\"0 #000000; 1 #ffffff\" entree=0.3", 16, 1, 1, 2, 0.3f);
	Valeur("rampe en palier", "ajouter rampe t arrets=\"0 #000000; 0.5 #ffffff\" lissage=palier entree=0.49", 16, 1, 1, 0, 0.f);
	Valeur("teinte : rouge + 120 = vert", "ajouter teinte t entree=#ff0000 teinte=120", 16, 1, 1, 1, 1.f);
	Valeur("teinte : saturation 0", "ajouter teinte t entree=#ff0000 saturation=0", 16, 1, 1, 2, 1.f);
	Valeur("flou d'un aplat", "ajouter flou t entree=0.7 rayon=0.1", 64, 5, 5, 0, 0.7f);
	Valeur("deformation d'un pixel", "ajouter degrade g forme=horizontal\najouter deformation t force=0.0625 champ=1\nrelier g -> t.entree", 16, 3, 0, 0, 0.28125f);
	Valeur("transformer : decale de 2 px", "ajouter degrade g forme=horizontal\najouter transformer t decaler_x=0.125\nrelier g -> t.entree", 16, 5, 0, 0, 0.21875f);
	Valeur("transformer : un quart de tour", "ajouter degrade g forme=horizontal\najouter transformer t tourner=90\nrelier g -> t.entree", 16, 0, 3, 0, 0.21875f);
	Valeur("inverser", "ajouter inverser t entree=0.2", 16, 0, 0, 0, 0.8f);
	Valeur("separer le vert", "ajouter separer t couleur=#00ff00", 16, 0, 0, 0, 1.f, 1);
	Valeur("combiner", "ajouter combiner t r=0.1 v=0.2 b=0.3", 16, 0, 0, 2, 0.3f);
	Valeur("melange au masque", "ajouter melange t fond=0.2 dessus=0.6 masque=0.25", 16, 0, 0, 0, 0.3f);
	Valeur("melange superposer", "ajouter melange t fond=0.25 dessus=0.5 mode=superposer", 16, 0, 0, 0, 0.25f);
	Valeur("math puissance", "ajouter math t operation=puissance a=0.5 b=1", 16, 0, 0, 0, 0.5f);
	Valeur("math borne", "ajouter math t operation=ajouter a=0.8 b=0.8", 16, 0, 0, 0, 1.f);
	Valeur("math non borne", "ajouter math t operation=ajouter a=0.8 b=0.8 borner=non", 16, 0, 0, 0, 1.6f);
	// pente : 1 sur toute la tuile, 100 mm sur 1 m = 0,1 ; normale x = -0,1/racine(1,01)
	Valeur("hauteur vers normale", "ajouter degrade g forme=horizontal\najouter normale t relief=100\nrelier g -> t", 16, 8, 8, 0, 0.5f - 0.5f * 0.0995037f);
	Valeur("repartition en grille", "ajouter repartition t colonnes=2 rangees=2 taille=1 taille_alea=0 rotation_alea=0 desordre=0 motif=0.6", 16, 4, 4, 0, 0.6f);
	Valeur("repartition vide", "ajouter repartition t presence=0", 16, 4, 4, 0, 0.f);
	Valeur("tissage : chaine dessus en (0,0)", "ajouter tissage t fils_x=4 fils_y=4 irregulier=0", 64, 8, 8, 0, 1.f, 2);

	{ // chaque type du catalogue se calcule (sauf image : il lui faut un fichier), borne et raccorde
		for (uint32 i = 0; i < NkTexNatureCount(); ++i) {
			const NkTexNature &n = NkTexNatureAt(i);
			if (NkString(n.cle) == NkString("sortie") || NkString(n.cle) == NkString("image"))
				continue;
			NkTexDocument d;
			NkString r, l("ajouter ");
			l.Append(n.cle);
			l.Append(" t");
			bool ok = d.Executer(l.CStr(), r);
			NkTexCartes c;
			ok = ok && d.Calculer(128, c, &r, true) && d.calcul.ImageDe(d.Trouve("t"));
			l.Append(" : ");
			l.Append(r);
			Verifie(ok, "le type se calcule", l.CStr());
		}
	}

	// ── 2. LE RACCORD, et sa contre-epreuve (--mutation) ─────────────────────
	{
		static const char *const T[] = {"ajouter bruit t", "ajouter cellules t", "ajouter bruit g\najouter flou t\nrelier g -> t.entree",
										"ajouter bruit g\najouter bruit h graine=9\najouter deformation t force=0.1\nrelier g -> t.entree\nrelier h -> t.champ",
										"ajouter forme g\najouter repartition t graine=5\nrelier g -> t.motif"};
		for (const char *x : T) {
			NkTexDocument d;
			NkString r;
			d.ExecuterTexte(x, r);
			NkTexCartes c;
			d.Calculer(256, c, &r, true);
			const NkTexImage *im = d.calcul.ImageDe(d.Trouve("t"));
			const float32 q = im ? NkTexRaccord(*im) : 99.f;
			char b[300];
			NkSnprintf(b, sizeof(b), "%.2f pour %s", (double)q, x);
			Verifie(q < 2.f, "raccord sans couture", b);
		}
	}

	// ── 3. LES COMMANDES : refus motives ─────────────────────────────────────
	const char *P = "ajouter bruit b\najouter rampe r\nrelier b -> r";
	Refus(P, "regler b octaves=40", "un entier de 1 a 8");
	Refus(P, "regler b octaves=2.5", "un entier de 1 a 8");
	Refus(P, "regler b octave=3", "Vouliez-vous dire « octaves »");
	Refus(P, "regler r entree=0.5", "delier d'abord");
	Refus(P, "regler r lissage=doux", "lineaire|lisse|palier");
	Refus(P, "regler b octaves=3 graine=-4", "un entier de 0"); // le premier reglage est defait aussi
	Refus(P, "ajouter bruits", "Vouliez-vous dire « bruit »");
	Refus(P, "ajouter valeur b", "deja pris");
	Refus(P, "relier r -> b", "n'a pas d'entree");
	Refus("ajouter inverser a\najouter inverser b\nrelier a -> b", "relier b -> a", "ne boucle pas");
	Refus(P, "relier b.bords -> r.entree", "n'a pas de sortie");
	Refus(P, "retirer sortie", "ne se retire pas");
	Refus(P, "retirer x", "aucun noeud nomme");
	Refus(P, "peindre b", "verbe inconnu");
	Refus(P, "appliquer Cube", "aucune scene");
	Refus(P, "taille 5000", "16 a 4096");
	Refus(P, "modele boi", "Vouliez-vous dire « bois »");

	// ── 4. ANNULER ET RETABLIR, octet pour octet, verbe par verbe ────────────
	static const char *const V[] = {"ajouter valeur x valeur=0.3", "retirer b", "relier b -> r.entree", "delier r.entree", "regler b octaves=2", "Régler b Échelle = 12, octaves = 3",
									"regler b.graine 7", "remplacer b cellules", "dupliquer r", "grouper \"Mon groupe\" b r", "renommer b grain", "placer b 12.5 -40", "ranger",
									"titre Bois clair", "taille 512", "tuile 0.25", "variante graine=3 teinte=30 echelle=2", "palette r #102030 #ffeedd #808080", "modele lin", "nouveau"};
	for (const char *v : V) {
		NkTexDocument d;
		NkString r, t0, t1, t2, t3;
		d.ExecuterTexte("ajouter bruit b\najouter rampe r\nrelier b -> r\nrelier r -> sortie.couleur", r);
		d.Ecrire(t0);
		const uint32 crans = d.NbAnnuler();
		const bool ok = d.Executer(v, r);
		d.Ecrire(t1);
		const bool un = d.NbAnnuler() == crans + 1;
		d.Executer("annuler", r);
		d.Ecrire(t2);
		d.Executer("retablir", r);
		d.Ecrire(t3);
		const bool meme = NkString(v) == NkString("relier b -> r.entree"); // rebrancher le meme fil : rien ne bouge
		Verifie(ok && un && t0 == t2 && t1 == t3 && (meme || !(t0 == t1)), v, t1.CStr());
		// le fichier : relu, il se reecrit a l'identique
		NkTexDocument e;
		NkString e1, err;
		const bool lu = e.Lire(t1.CStr(), &err);
		e.Ecrire(e1);
		Verifie(lu && e1 == t1, "aller-retour du fichier", lu ? e1.CStr() : err.CStr());
	}
	{ // un lot = un cran ; un refus est situe par sa ligne ; tout ou rien
		NkTexDocument d;
		NkString r, t0, t1;
		d.Ecrire(t0);
		Verifie(d.ExecuterTexte("ajouter bruit a\n# note\nregler a octave=2\najouter bruit c", r) == 1 && d.NbAnnuler() == 1 && Contient(r, "ligne 3 : "), "un lot, un cran, une ligne", r.CStr());
		d.Annuler();
		d.Ecrire(t1);
		Verifie(t0 == t1, "annuler un lot");
		d.ExecuterTexte("ajouter bruit a\npeindre", r, true);
		d.Ecrire(t1);
		Verifie(t0 == t1 && d.NbAnnuler() == 0, "tout ou rien");
	}
	{ // remplacer garde les liens ; la memoire par noeud ne recalcule que l'aval
		NkTexDocument d;
		NkString r;
		d.ExecuterTexte("ajouter bruit a\najouter bruit b\najouter math m\nrelier a -> m.a\nrelier b -> m.b\nrelier m -> sortie.couleur", r);
		NkTexCartes c;
		d.Calculer(64, c);
		const uint32 tous = d.calcul.DerniersCalcules();
		d.Calculer(64, c);
		const uint32 zero = d.calcul.DerniersCalcules();
		d.Executer("regler a octaves=2", r);
		d.Calculer(64, c);
		const uint32 aval = d.calcul.DerniersCalcules();
		char b[96];
		NkSnprintf(b, sizeof(b), "%u puis %u puis %u", tous, zero, aval);
		Verifie(tous == 4 && zero == 0 && aval == 3, "la memoire par noeud", b);
		d.Executer("remplacer a cellules", r);
		Verifie(Contient(r, "liens gardes : 1 sur 1"), "remplacer garde les liens", r.CStr());
	}

	// ── 5. LA BIBLIOTHEQUE ───────────────────────────────────────────────────
	for (uint32 i = 0; i < NkTexModeleCount(); ++i) {
		NkTexDocument d;
		NkString r;
		const bool lu = d.Lire(NkTexModeleAt(i).texte, &r);
		NkTexCartes c;
		const bool ok = lu && d.Calculer(256, c, &r);
		const float32 q = ok ? NkTexRaccord(c.couleur) : 99.f, h = ok ? NkTexRaccord(c.hauteur) : 99.f;
		char b[500];
		NkSnprintf(b, sizeof(b), "%s : couleur %.2f, hauteur %.2f %s", NkTexModeleAt(i).cle, (double)q, (double)h, r.CStr());
		Verifie(ok && q < 2.f, "modele", b);
		Dire(b);
	}

	char b[120];
	NkSnprintf(b, sizeof(b), "BANC TEXTURES : %u cas, %u rouges", sCas, sRouges);
	Dire(b);
	return (int)sRouges;
}
