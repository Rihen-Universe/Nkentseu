// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Applications/NkTexGrapheBanc/src/main.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// LE BANC DES TEXTURES NODALES (NkTexGraphe, NkTexDocument, NkTexModeles), sans carte
// graphique. Code de sortie : le nombre d'echecs.
//   NkTexGrapheBanc                 tous les cas
//   NkTexGrapheBanc --mutation      contre-epreuve : bruits non periodiques (doit rougir)
//   NkTexGrapheBanc --references <dossier>  les cartes de NkMatieresProcedurales, pour la planche
//   NkTexGrapheBanc --mutation-atelier contre-epreuve : un curseur glisse n'est plus un seul cran
//   NkTexGrapheBanc --mutation-ecart contre-epreuve : les fils coupes au canevas ne s'ecrivent plus
//   NkTexGrapheBanc --mutation-ia   contre-epreuve : les refus ne reviennent plus au modele
//   NkTexGrapheBanc --mutation-pile contre-epreuve : ranger un calque ne refait plus les fils
//   NkTexGrapheBanc --mutation-dessous contre-epreuve : un masque ne suit plus ce qu'il a sous lui
//   NkTexGrapheBanc --seul-pile     les calques seulement
//   NkTexGrapheBanc --planches <d>  ecrit chaque modele en PNG dans <d> : cartes, tuile repetee
//                                   3 x 3, boule eclairee
//   NkTexGrapheBanc --ia <modele> <d> [dix|essais|neuves] [n]   un vrai modele local (ia.cpp)

#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h"
#include "NKRenderer/Tools/PathTracer/NkMatieresProcedurales.h"
#include "NKTexture/NkTexAgent.h"
#include "NKTexture/NkTexAtelier.h"
#include "NKTexture/NkTexPile.h"
#include "NKTexture/NkTexReglages.h"
#include "NKTexture/NkTexEcart.h"
#include "NKTexture/NkTexIA.h"
#include "ia.h"

using namespace nkentseu;
using namespace nkentseu::textures;

static uint32 sCas = 0, sRouges = 0;

static void Dire(const char *s) {
	NkFputs(s, NkStdStream::NK_StdStream_Output);
	NkFputs("\n", NkStdStream::NK_StdStream_Output);
}
static void Verifie(bool ok, const char *nom, const char *detail = "") {
	++sCas;
	sRouges += ok ? 0u : 1u;
	if (!ok) {
		NkFputs("ROUGE ", NkStdStream::NK_StdStream_Output);
		NkFputs(nom, NkStdStream::NK_StdStream_Output);
		NkFputs(" : ", NkStdStream::NK_StdStream_Output);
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
	// Les options se combinent, dans n'importe quel ordre. Une mutation inconnue arrete le banc : un vert obtenu sans la
	// mutation demandee ferait croire que la contre-epreuve ne voit rien.
	bool seulAgent = false, seulPile = false;
	for (int i = 1; i < argc; ++i) {
		const NkString o(argv[i]);
		if (o == NkString("--mutation"))
			NkTexMutationNonPeriodique(true);
		else if (o == NkString("--mutation-atelier"))
			NkTexMutationAtelier(true);
		else if (o == NkString("--mutation-ecart"))
			NkTexMutationEcart(true);
		else if (o == NkString("--mutation-ia"))
			NkTexMutationIASansRetour(true);
		else if (o == NkString("--mutation-chantier"))
			NkTexMutationChantier(true);
		else if (o == NkString("--mutation-plafond"))
			NkTexMutationSansPlafond(true);
		else if (o == NkString("--mutation-refus"))
			NkTexMutationRefusAvale(true);
		else if (o == NkString("--mutation-pile"))
			NkTexMutationPile(1);
		else if (o == NkString("--mutation-dessous"))
			NkTexMutationPile(2);
		else if (o == NkString("--mutation-prises"))
			NkTexMutationPrises(true);
		else if (o == NkString("--seul-reglages")) { // les reglages seulement ; la mutation se donne AVANT
			unsigned n = 0;
			const unsigned r = BancReglages(&n);
			char b[120];
			NkSnprintf(b, sizeof(b), "BANC REGLAGES : %u cas, %u rouges", n, r);
			Dire(b);
			return (int)r;
		} else if (o == NkString("--seul-noeuds")) { // les noeuds des familles seulement ; la mutation se donne AVANT
			unsigned n = 0;
			const unsigned r = BancNoeuds(&n);
			char b[120];
			NkSnprintf(b, sizeof(b), "BANC NOEUDS : %u cas, %u rouges", n, r);
			Dire(b);
			return (int)r;
		} else if (o == NkString("--seul-agent"))
			seulAgent = true;
		else if (o == NkString("--seul-pile"))
			seulPile = true;
		else if (o.StartsWith("--mutation")) {
			Dire((NkString("mutation inconnue : ") + o).CStr());
			return 2;
		} else
			continue;
		Dire((NkString("option : ") + o).CStr());
	}
	if (seulAgent || seulPile) { // en travaillant sur l'assistant, ou sur les calques : leurs cas seulement
		unsigned n = 0;
		const unsigned r = seulPile ? BancPile(&n) : BancAgent(&n);
		char b[120];
		NkSnprintf(b, sizeof(b), "BANC %s : %u cas, %u rouges", seulPile ? "CALQUES" : "ASSISTANT", n, r);
		Dire(b);
		return (int)r;
	}
	if (argc > 1 && NkString(argv[1]) == NkString("--agent"))
		return BancAgentModele(argc, argv);
	if (argc > 1 && NkString(argv[1]) == NkString("--faux"))
		return BancFaux(argc, argv);
	if (argc > 1 && NkString(argv[1]) == NkString("--ia"))
		return BancIA(argc, argv);
	if (argc > 2 && NkString(argv[1]) == NkString("--references")) { // les cartes du lanceur de rayons : ce que la bibliotheque doit valoir
		for (int32 i = 0; i < renderer::kMatClasses; ++i) {
			float32 m[3];
			char chemin[400];
			if (!renderer::NkMatiereDe(i).cartes)
				continue;
			sRouges += renderer::NkMatiereGenerer(i, argv[2], 1024, m) ? 0u : 1u;
			renderer::NkMatiereChemin(i, argv[2], 0, chemin, 400);
			Dire(chemin);
		}
		return (int)sRouges;
	}
	if (argc > 3 && NkString(argv[1]) == NkString("--motifs"))
		return BancMotifs(argv[2], argv[3]);
	if (argc > 2 && NkString(argv[1]) == NkString("--noeuds"))
		return BancNoeudsImages(argc, argv);
	if (argc > 3 && NkString(argv[1]) == NkString("--matieres"))
		return BancMatieres(argc, argv);
	if (argc > 2 && NkString(argv[1]) == NkString("--planches")) {
		for (uint32 i = 0; i < NkTexModeleCount(); ++i) {
			NkTexDocument d;
			NkString r, cmd("modele ");
			bool voulu = argc < 4; // --planches <dossier> [cle...]
			for (int32 k = 3; k < argc; ++k)
				voulu = voulu || NkString(argv[k]) == NkString(NkTexModeleAt(i).cle);
			if (!voulu)
				continue;
			cmd.Append(NkTexModeleAt(i).cle);
			d.Executer(cmd.CStr(), r);
			if (!d.Exporter(argv[2], 1024, r))
				++sRouges;
			Dire(r.CStr());
			NkTexCartes c;
			NkTexImage im;
			d.Calculer(512, c, &r);
			NkString base(argv[2]);
			base.Append("/");
			base.Append(NkTexModeleAt(i).cle);
			if (NkTexRepete(c.couleur, 768, 3, im))
				NkTexEcrirePNG(im, (base + NkString("_3x3.png")).CStr(), true);
			if (NkTexBoule(c, 768, 2.f, im))
				NkTexEcrirePNG(im, (base + NkString("_boule.png")).CStr(), true);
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
	// Les attendus qui suivent viennent d'un calcul separe (Python, memes formules ecrites a neuf), pas du moteur.
	Valeur("bruit, une octave", "ajouter bruit t echelle_x=4 echelle_y=4 octaves=1", 16, 5, 9, 0, 0.537726f);
	Valeur("bruit, deux octaves", "ajouter bruit t echelle_x=4 echelle_y=4 octaves=2", 16, 5, 9, 0, 0.499574f);
	Valeur("cellules, distance", "ajouter cellules t echelle_x=4 echelle_y=4", 16, 5, 9, 0, 0.454537f);
	Valeur("cellules, bords", "ajouter cellules t echelle_x=4 echelle_y=4", 16, 5, 9, 0, 0.417187f, 1);
	Valeur("cellules, identite", "ajouter cellules t echelle_x=4 echelle_y=4", 16, 5, 9, 0, 0.118516f, 2);
	// une marche nette au milieu, sigma d'un pixel : noyau 1, e^-0.5, e^-2, e^-4.5
	const char *kMarche = "ajouter degrade g forme=horizontal\najouter seuil s bas=0.499 haut=0.501\najouter flou t rayon=0.03125\nrelier g -> s\nrelier s -> t.entree";
	Valeur("flou d'une marche, cote clair", kMarche, 32, 16, 4, 0, 0.699525f);
	Valeur("flou d'une marche, cote sombre", kMarche, 32, 15, 4, 0, 0.300475f);
	Valeur("flou : le bord gauche recoit le bord droit", kMarche, 32, 0, 4, 0, 0.300475f);
	Valeur("mosaique : la moyenne de la case", "ajouter degrade g forme=horizontal\najouter mosaique t colonnes=2 rangees=2\nrelier g -> t.entree", 16, 3, 5, 0, 0.25f);
	Valeur("transformer en livre, page gauche", "ajouter degrade g forme=horizontal\najouter transformer t repeter=2 miroir=livre\nrelier g -> t.entree", 16, 3, 0, 0, 0.4375f);
	Valeur("transformer en livre, page droite", "ajouter degrade g forme=horizontal\najouter transformer t repeter=2 miroir=livre\nrelier g -> t.entree", 16, 11, 0, 0, 0.5625f);
	Valeur("transformer, repeter_y", "ajouter degrade g forme=vertical\najouter transformer t repeter_y=2\nrelier g -> t.entree", 16, 0, 3, 0, 0.4375f);
	Valeur("forme feuille, profil", "ajouter forme t genre=feuille taille=1", 16, 8, 8, 0, 0.941232f, 1);
	Valeur("forme brin, profil", "ajouter forme t genre=brin taille=1", 16, 8, 8, 0, 0.582966f, 1);
	// variante et palette, jugees sur les couleurs qu'elles posent
	Valeur("variante : rouge + 120 degres, vert", "ajouter uniforme t couleur=#800000\nvariante teinte=120", 16, 0, 0, 1, 0.215861f);
	Valeur("variante : rouge + 120 degres, plus de rouge", "ajouter uniforme t couleur=#800000\nvariante teinte=120", 16, 0, 0, 0, 0.f);
	Valeur("variante : lumiere de moitie", "ajouter uniforme t couleur=#ff0000\nvariante lumiere=0.5", 16, 0, 0, 0, 0.5f, 0, 0.004f);
	Valeur("palette : le sombre au pied", "ajouter rampe t entree=0\npalette t #ffeedd #102030", 16, 0, 0, 2, 0.029557f);
	Valeur("palette : le clair au bout", "ajouter rampe t entree=1\npalette t #ffeedd #102030", 16, 0, 0, 0, 1.f);

	{ // apercu ecrit l'image, le noeud image la relit, palette en tire ses couleurs, mesurer la decrit
		NkTexDocument d;
		NkString r, s;
		// un quart rouge pur, trois quarts noirs, sur 256 pixels
		d.ExecuterTexte("ajouter degrade g forme=horizontal\najouter rampe q arrets=\"0 #000000; 0.75 #ff0000\" lissage=palier\nrelier g -> q", r);
		const bool a = d.Executer("apercu q Build/nktex_banc_quart.png", r) && d.Executer("apercu g Build/nktex_banc_degrade.png", r);
		Verifie(a, "apercu ecrit un png", r.CStr());
		// 4096 points en cinq groupes : trois noirs, un a 204 rouges sur 819 (#89), un rouge
		d.ExecuterTexte("ajouter rampe p\nrelier g -> p", r);
		const bool b = d.Executer("palette p Build/nktex_banc_quart.png", r);
		const char *kAttendu = "0 #000000; 0.25 #000000; 0.5 #000000; 0.75 #890000; 1 #ff0000";
		Verifie(b && Contient(r, kAttendu), "palette tiree d'une image", r.CStr());
		s = NkString();
		const bool m = d.Executer("mesurer g", s);
		Verifie(m && Contient(s, "moyenne 0.500, de 0.002 a 0.998, ecart type 0.289, satures 0.0 %") && Contient(s, "COUTURE VISIBLE"), "mesurer un degrade", s.CStr());
		Verifie(!d.Executer("apercu g Build/nulle_part/x.png", r) && Contient(r, "ecriture impossible"), "apercu dans un dossier absent", r.CStr());
	}
	// le degre 60,5/256 vaut 60 sur 255 dans le fichier, relu en lineaire
	Valeur("image : une ligne lue dans un png", "ajouter image t fichier=Build/nktex_banc_degrade.png", 256, 60, 9, 1, 0.045186f);
	Valeur("image : le rouge du quart droit", "ajouter image t fichier=Build/nktex_banc_quart.png", 256, 200, 9, 0, 1.f);
	Valeur("image : pas de vert dans le rouge", "ajouter image t fichier=Build/nktex_banc_quart.png", 256, 200, 9, 1, 0.f);
	{
		NkTexDocument d;
		NkString r;
		NkTexCartes c;
		d.ExecuterTexte("ajouter image t fichier=Build/absente.png\nrelier t -> sortie.couleur", r);
		Verifie(!d.Calculer(16, c, &r) && Contient(r, "image illisible"), "image absente : un refus qui la nomme", r.CStr());
	}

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

	// ── 6. L'IA, SANS MODELE : couche, lecture des reponses, session ─────────
	{
		unsigned n = 0;
		sRouges += BancIASansModele(&n);
		sCas += n;
	}

	// ── 7. LA COPIE DU CANEVAS : ce que la souris fait devient des commandes ──
	{
		unsigned n = 0;
		sRouges += BancEcart(&n);
		sCas += n;
		sRouges += BancAtelier(&n);
		sCas += n;
		sRouges += BancAgent(&n);
		sCas += n;
		sRouges += BancPile(&n);
		sCas += n;
		sRouges += BancReglages(&n);
		sCas += n;
		sRouges += BancNoeuds(&n);
		sCas += n;
	}

	char b[120];
	NkSnprintf(b, sizeof(b), "BANC TEXTURES : %u cas, %u rouges", sCas, sRouges);
	Dire(b);
	return (int)sRouges;
}
