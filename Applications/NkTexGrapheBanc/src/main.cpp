/**
 * @file main.cpp
 * @brief @File    Applications/NkTexGrapheBanc/src/main.cpp
 * @details LE BANC DES TEXTURES NODALES (NkTexGraphe, NkTexDocument, NkTexModeles), sans carte
 *          graphique. Code de sortie : le nombre d'echecs.
 *            NkTexGrapheBanc                 tous les cas
 *            NkTexGrapheBanc --mutation      contre-epreuve : bruits non periodiques (doit rougir)
 *            NkTexGrapheBanc --references <dossier>  les cartes de NkMatieresProcedurales, pour la planche
 *            NkTexGrapheBanc --mutation-atelier contre-epreuve : un curseur glisse n'est plus un seul cran
 *            NkTexGrapheBanc --mutation-ecart contre-epreuve : les fils coupes au canevas ne s'ecrivent plus
 *            NkTexGrapheBanc --mutation-ia   contre-epreuve : les refus ne reviennent plus au modele
 *            NkTexGrapheBanc --mutation-pile contre-epreuve : ranger un calque ne refait plus les fils
 *            NkTexGrapheBanc --mutation-dessous contre-epreuve : un masque ne suit plus ce qu'il a sous lui
 *            NkTexGrapheBanc --seul-pile     les calques seulement
 *            NkTexGrapheBanc --planches <d>  ecrit chaque modele en PNG dans <d> : cartes, tuile repetee
 *                                            3 x 3, boule eclairee
 *            NkTexGrapheBanc --ia <modele> <d> [dix|essais|neuves] [n]   un vrai modele local (ai.cpp)
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h"
#include "NKRenderer/Tools/PathTracer/NkMatieresProcedurales.h"
#include "NKTexture/NkTexAgent.h"
#include "NKTexture/NkTexWorkshop.h"
#include "NKTexture/NkTexStack.h"
#include "NKTexture/NkTexSettings.h"
#include "NKTexture/NkTexDiff.h"
#include "NKTexture/NkTexAI.h"
#include "ai.h"

using namespace nkentseu;
using namespace nkentseu::textures;

static uint32 sCase = 0, sRed = 0;

static void Dire(const char *s) {
	NkFputs(s, NkStdStream::NK_StdStream_Output);
	NkFputs("\n", NkStdStream::NK_StdStream_Output);
}

static void Verified(bool ok, const char *name, const char *detail = "") {
	++sCase;
	sRed += ok ? 0u : 1u;
	if (!ok) {
		NkFputs("ROUGE ", NkStdStream::NK_StdStream_Output);
		NkFputs(name, NkStdStream::NK_StdStream_Output);
		NkFputs(" : ", NkStdStream::NK_StdStream_Output);
		Dire(detail);
	}
}

static bool Contains(const NkString &s, const char *m) {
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
static void Value(const char *name, const char *text, int32 size, int32 x, int32 y, int32 channel, float32 expected,
				  uint32 output = 0, float32 tol = 1e-4f) {
	NkTexDocument d;
	NkString r;
	char b[400];
	if (d.ExecuteText(text, r)) {
		Verified(false, name, r.CStr());
		return;
	}
	NkTexMaps c;
	const bool ok = d.Compute(size, c, &r, true);
	const NkTexImage *im = ok ? d.evaluator.ImageOf(d.FindNode("t"), output) : nullptr;
	const float32 v = im ? im->Channel(x, y, channel) : -999.f;
	NkSnprintf(b, sizeof(b), "attendu %.5f, lu %.5f %s", (double)expected, (double)v, r.CStr());
	Verified(im && v - expected < tol && expected - v < tol, name, b);
}

static void Refusal(const char *preparation, const char *line, const char *reason) {
	NkTexDocument d;
	NkString r, before, after;
	d.ExecuteText(preparation, r);
	d.Write(before);
	const uint32 crans = d.UndoCount();
	const bool ok = d.Execute(line, r);
	d.Write(after);
	NkString det(line);
	det.Append(" => ");
	det.Append(r);
	Verified(!ok && Contains(r, reason) && before == after && d.UndoCount() == crans, "refus motive, sans rien changer",
			 det.CStr());
}

int main(int argc, char **argv) {
	// Les options se combinent, dans n'importe quel ordre. Une mutation inconnue arrete le banc : un vert obtenu sans
	// la mutation demandee ferait croire que la contre-epreuve ne voit rien.
	bool agentOnly = false, stackOnly = false;
	for (int i = 1; i < argc; ++i) {
		const NkString o(argv[i]);
		if (o == NkString("--mutation"))
			NkTexMutationNonPeriodic(true);
		else if (o == NkString("--mutation-atelier"))
			NkTexMutationWorkshop(true);
		else if (o == NkString("--mutation-ecart"))
			NkTexMutationDiff(true);
		else if (o == NkString("--mutation-ia"))
			NkTexMutationAINoFeedback(true);
		else if (o == NkString("--mutation-chantier"))
			NkTexMutationJob(true);
		else if (o == NkString("--mutation-plafond"))
			NkTexMutationNoCap(true);
		else if (o == NkString("--mutation-refus"))
			NkTexMutationSwallowedRefusal(true);
		else if (o == NkString("--mutation-pile"))
			NkTexMutationStack(1);
		else if (o == NkString("--mutation-dessous"))
			NkTexMutationStack(2);
		else if (o == NkString("--mutation-prises"))
			NkTexMutationSockets(true);
		else if (o == NkString("--seul-reglages")) { // les reglages seulement ; la mutation se donne AVANT
			unsigned n = 0;
			const unsigned r = BenchSettings(&n);
			char b[120];
			NkSnprintf(b, sizeof(b), "BANC REGLAGES : %u cas, %u rouges", n, r);
			Dire(b);
			return (int)r;
		} else if (o == NkString("--seul-noeuds")) { // les noeuds des familles seulement ; la mutation se donne AVANT
			unsigned n = 0;
			const unsigned r = BenchNodes(&n);
			char b[120];
			NkSnprintf(b, sizeof(b), "BANC NOEUDS : %u cas, %u rouges", n, r);
			Dire(b);
			return (int)r;
		} else if (o == NkString("--seul-agent"))
			agentOnly = true;
		else if (o == NkString("--seul-pile"))
			stackOnly = true;
		else if (o.StartsWith("--mutation")) {
			Dire((NkString("mutation inconnue : ") + o).CStr());
			return 2;
		} else
			continue;
		Dire((NkString("option : ") + o).CStr());
	}
	if (agentOnly || stackOnly) { // en travaillant sur l'assistant, ou sur les calques : leurs cas seulement
		unsigned n = 0;
		const unsigned r = stackOnly ? BenchStack(&n) : BenchAgent(&n);
		char b[120];
		NkSnprintf(b, sizeof(b), "BANC %s : %u cas, %u rouges", stackOnly ? "CALQUES" : "ASSISTANT", n, r);
		Dire(b);
		return (int)r;
	}
	if (argc > 1 && NkString(argv[1]) == NkString("--agent"))
		return BenchAgentModel(argc, argv);
	if (argc > 1 && NkString(argv[1]) == NkString("--faux"))
		return BenchFake(argc, argv);
	if (argc > 1 && NkString(argv[1]) == NkString("--ia"))
		return BenchAI(argc, argv);
	if (argc > 2 &&
		NkString(argv[1]) ==
			NkString("--references")) { // les cartes du lanceur de rayons : ce que la bibliotheque doit valoir
		for (int32 i = 0; i < renderer::NK_MaterialClass_Count; ++i) {
			float32 m[3];
			char path[400];
			if (!renderer::NkMatiereDe(i).cartes)
				continue;
			sRed += renderer::NkMaterialGenerate(i, argv[2], 1024, m) ? 0u : 1u;
			renderer::NkMaterialPath(i, argv[2], 0, path, 400);
			Dire(path);
		}
		return (int)sRed;
	}
	if (argc > 3 && NkString(argv[1]) == NkString("--motifs"))
		return BenchPatterns(argv[2], argv[3]);
	if (argc > 2 && NkString(argv[1]) == NkString("--noeuds"))
		return BenchImageNodes(argc, argv);
	if (argc > 3 && NkString(argv[1]) == NkString("--matieres"))
		return BenchSubstances(argc, argv);
	if (argc > 2 && NkString(argv[1]) == NkString("--planches")) {
		for (uint32 i = 0; i < NkTexPresetCount(); ++i) {
			NkTexDocument d;
			NkString r, cmd("modele ");
			bool voulu = argc < 4; // --planches <dossier> [cle...]
			for (int32 k = 3; k < argc; ++k)
				voulu = voulu || NkString(argv[k]) == NkString(NkTexPresetAt(i).key);
			if (!voulu)
				continue;
			cmd.Append(NkTexPresetAt(i).key);
			d.Execute(cmd.CStr(), r);
			if (!d.ExportToFolder(argv[2], 1024, r))
				++sRed;
			Dire(r.CStr());
			NkTexMaps c;
			NkTexImage im;
			d.Compute(512, c, &r);
			NkString base(argv[2]);
			base.Append("/");
			base.Append(NkTexPresetAt(i).key);
			if (NkTexRepeat(c.color, 768, 3, im))
				NkTexWritePNG(im, (base + NkString("_3x3.png")).CStr(), true);
			if (NkTexSphere(c, 768, 2.f, im))
				NkTexWritePNG(im, (base + NkString("_boule.png")).CStr(), true);
		}
		return (int)sRed;
	}

	// ── 1. CHAQUE NOEUD, CONTRE UNE VALEUR CALCULEE A LA MAIN ────────────────
	Value("valeur", "ajouter valeur t valeur=0.25", 16, 3, 3, 0, 0.25f);
	Value("uniforme sRGB 128 -> lineaire", "ajouter uniforme t couleur=#800000", 16, 0, 0, 0, 0.215861f);
	Value("damier case 0", "ajouter damier t colonnes=2 rangees=2", 16, 2, 2, 0, 0.f);
	Value("damier case 1", "ajouter damier t colonnes=2 rangees=2", 16, 10, 2, 0, 1.f);
	// pixel 3 sur 16 : u = 3,5/16 = 0,21875
	Value("degrade horizontal", "ajouter degrade t forme=horizontal", 16, 3, 0, 0, 0.21875f);
	Value("degrade miroir", "ajouter degrade t forme=miroir_x", 16, 3, 0, 0, 0.4375f);
	Value("onde scie", "ajouter onde t repeter_x=2 profil=scie", 16, 3, 0, 0, 0.4375f);
	Value("onde triangle", "ajouter onde t repeter_x=2 profil=triangle", 16, 3, 0, 0, 0.875f);
	Value("onde ondulee par son champ",
		  "ajouter valeur c valeur=0.5\najouter onde t repeter_x=0 ondulation=0.5 profil=scie\nrelier c -> t.champ", 16,
		  3, 0, 0, 0.25f);
	// carre de cote 0,5 : le pixel 8 (u = 0,53125) est a 0,125 du centre, profil 0,875
	Value("forme carre, profil", "ajouter forme t genre=carre taille=0.5", 16, 8, 8, 0, 0.875f, 1);
	Value("forme disque, dehors", "ajouter forme t genre=disque taille=0.5", 16, 0, 0, 0, 0.f);
	Value("forme anneau, trou", "ajouter forme t genre=anneau taille=1 creux=0.5", 64, 32, 32, 0, 0.f);
	Value("briques, coeur", "ajouter briques t colonnes=2 rangees=2 joint=0.1 adouci=0.01", 16, 3, 3, 0, 1.f);
	Value("briques, joint", "ajouter briques t colonnes=2 rangees=2 joint=0.1 adouci=0.01", 16, 0, 3, 0, 0.f);
	Value("niveaux",
		  "ajouter valeur v valeur=0.5\najouter niveaux t noir=0.25 blanc=0.75 gamma=2 sortie_haut=0.5\nrelier v -> t",
		  16, 1, 1, 0, 0.353553f);
	Value("seuil au milieu", "ajouter seuil t bas=0 haut=1 entree=0.25", 16, 1, 1, 0, 0.15625f);
	Value("rampe a mi-chemin", "ajouter rampe t arrets=\"0 #000000; 1 #ffffff\" entree=0.3", 16, 1, 1, 2, 0.3f);
	Value("rampe en palier", "ajouter rampe t arrets=\"0 #000000; 0.5 #ffffff\" lissage=palier entree=0.49", 16, 1, 1,
		  0, 0.f);
	Value("teinte : rouge + 120 = vert", "ajouter teinte t entree=#ff0000 teinte=120", 16, 1, 1, 1, 1.f);
	Value("teinte : saturation 0", "ajouter teinte t entree=#ff0000 saturation=0", 16, 1, 1, 2, 1.f);
	Value("flou d'un aplat", "ajouter flou t entree=0.7 rayon=0.1", 64, 5, 5, 0, 0.7f);
	Value("deformation d'un pixel",
		  "ajouter degrade g forme=horizontal\najouter deformation t force=0.0625 champ=1\nrelier g -> t.entree", 16, 3,
		  0, 0, 0.28125f);
	Value("transformer : decale de 2 px",
		  "ajouter degrade g forme=horizontal\najouter transformer t decaler_x=0.125\nrelier g -> t.entree", 16, 5, 0,
		  0, 0.21875f);
	Value("transformer : un quart de tour",
		  "ajouter degrade g forme=horizontal\najouter transformer t tourner=90\nrelier g -> t.entree", 16, 0, 3, 0,
		  0.21875f);
	Value("inverser", "ajouter inverser t entree=0.2", 16, 0, 0, 0, 0.8f);
	Value("separer le vert", "ajouter separer t couleur=#00ff00", 16, 0, 0, 0, 1.f, 1);
	Value("combiner", "ajouter combiner t r=0.1 v=0.2 b=0.3", 16, 0, 0, 2, 0.3f);
	Value("melange au masque", "ajouter melange t fond=0.2 dessus=0.6 masque=0.25", 16, 0, 0, 0, 0.3f);
	Value("melange superposer", "ajouter melange t fond=0.25 dessus=0.5 mode=superposer", 16, 0, 0, 0, 0.25f);
	Value("math puissance", "ajouter math t operation=puissance a=0.5 b=1", 16, 0, 0, 0, 0.5f);
	Value("math borne", "ajouter math t operation=ajouter a=0.8 b=0.8", 16, 0, 0, 0, 1.f);
	Value("math non borne", "ajouter math t operation=ajouter a=0.8 b=0.8 borner=non", 16, 0, 0, 0, 1.6f);
	// pente : 1 sur toute la tuile, 100 mm sur 1 m = 0,1 ; normale x = -0,1/racine(1,01)
	Value("hauteur vers normale", "ajouter degrade g forme=horizontal\najouter normale t relief=100\nrelier g -> t", 16,
		  8, 8, 0, 0.5f - 0.5f * 0.0995037f);
	Value("repartition en grille",
		  "ajouter repartition t colonnes=2 rangees=2 taille=1 taille_alea=0 rotation_alea=0 desordre=0 motif=0.6", 16,
		  4, 4, 0, 0.6f);
	Value("repartition vide", "ajouter repartition t presence=0", 16, 4, 4, 0, 0.f);
	Value("tissage : chaine dessus en (0,0)", "ajouter tissage t fils_x=4 fils_y=4 irregulier=0", 64, 8, 8, 0, 1.f, 2);
	// Les attendus qui suivent viennent d'un calcul separe (Python, memes formules ecrites a neuf), pas du moteur.
	Value("bruit, une octave", "ajouter bruit t echelle_x=4 echelle_y=4 octaves=1", 16, 5, 9, 0, 0.537726f);
	Value("bruit, deux octaves", "ajouter bruit t echelle_x=4 echelle_y=4 octaves=2", 16, 5, 9, 0, 0.499574f);
	Value("cellules, distance", "ajouter cellules t echelle_x=4 echelle_y=4", 16, 5, 9, 0, 0.454537f);
	Value("cellules, bords", "ajouter cellules t echelle_x=4 echelle_y=4", 16, 5, 9, 0, 0.417187f, 1);
	Value("cellules, identite", "ajouter cellules t echelle_x=4 echelle_y=4", 16, 5, 9, 0, 0.118516f, 2);
	// une marche nette au milieu, sigma d'un pixel : noyau 1, e^-0.5, e^-2, e^-4.5
	const char *kStep = "ajouter degrade g forme=horizontal\najouter seuil s bas=0.499 haut=0.501\najouter flou t "
						"rayon=0.03125\nrelier g -> s\nrelier s -> t.entree";
	Value("flou d'une marche, cote clair", kStep, 32, 16, 4, 0, 0.699525f);
	Value("flou d'une marche, cote sombre", kStep, 32, 15, 4, 0, 0.300475f);
	Value("flou : le bord gauche recoit le bord droit", kStep, 32, 0, 4, 0, 0.300475f);
	Value("mosaique : la moyenne de la case",
		  "ajouter degrade g forme=horizontal\najouter mosaique t colonnes=2 rangees=2\nrelier g -> t.entree", 16, 3, 5,
		  0, 0.25f);
	Value("transformer en livre, page gauche",
		  "ajouter degrade g forme=horizontal\najouter transformer t repeter=2 miroir=livre\nrelier g -> t.entree", 16,
		  3, 0, 0, 0.4375f);
	Value("transformer en livre, page droite",
		  "ajouter degrade g forme=horizontal\najouter transformer t repeter=2 miroir=livre\nrelier g -> t.entree", 16,
		  11, 0, 0, 0.5625f);
	Value("transformer, repeter_y",
		  "ajouter degrade g forme=vertical\najouter transformer t repeter_y=2\nrelier g -> t.entree", 16, 0, 3, 0,
		  0.4375f);
	Value("forme feuille, profil", "ajouter forme t genre=feuille taille=1", 16, 8, 8, 0, 0.941232f, 1);
	Value("forme brin, profil", "ajouter forme t genre=brin taille=1", 16, 8, 8, 0, 0.582966f, 1);
	// variante et palette, jugees sur les couleurs qu'elles posent
	Value("variante : rouge + 120 degres, vert", "ajouter uniforme t couleur=#800000\nvariante teinte=120", 16, 0, 0, 1,
		  0.215861f);
	Value("variante : rouge + 120 degres, plus de rouge", "ajouter uniforme t couleur=#800000\nvariante teinte=120", 16,
		  0, 0, 0, 0.f);
	Value("variante : lumiere de moitie", "ajouter uniforme t couleur=#ff0000\nvariante lumiere=0.5", 16, 0, 0, 0, 0.5f,
		  0, 0.004f);
	Value("palette : le sombre au pied", "ajouter rampe t entree=0\npalette t #ffeedd #102030", 16, 0, 0, 2, 0.029557f);
	Value("palette : le clair au bout", "ajouter rampe t entree=1\npalette t #ffeedd #102030", 16, 0, 0, 0, 1.f);

	{ // apercu ecrit l'image, le noeud image la relit, palette en tire ses couleurs, mesurer la decrit
		NkTexDocument d;
		NkString r, s;
		// un quart rouge pur, trois quarts noirs, sur 256 pixels
		d.ExecuteText("ajouter degrade g forme=horizontal\najouter rampe q arrets=\"0 #000000; 0.75 #ff0000\" "
					  "lissage=palier\nrelier g -> q",
					  r);
		const bool a = d.Execute("apercu q Build/nktex_banc_quart.png", r) &&
					   d.Execute("apercu g Build/nktex_banc_degrade.png", r);
		Verified(a, "apercu ecrit un png", r.CStr());
		// 4096 points en cinq groupes : trois noirs, un a 204 rouges sur 819 (#89), un rouge
		d.ExecuteText("ajouter rampe p\nrelier g -> p", r);
		const bool b = d.Execute("palette p Build/nktex_banc_quart.png", r);
		const char *kExpected = "0 #000000; 0.25 #000000; 0.5 #000000; 0.75 #890000; 1 #ff0000";
		Verified(b && Contains(r, kExpected), "palette tiree d'une image", r.CStr());
		s = NkString();
		const bool m = d.Execute("mesurer g", s);
		Verified(m && Contains(s, "moyenne 0.500, de 0.002 a 0.998, ecart type 0.289, satures 0.0 %") &&
					 Contains(s, "COUTURE VISIBLE"),
				 "mesurer un degrade", s.CStr());
		Verified(!d.Execute("apercu g Build/nulle_part/x.png", r) && Contains(r, "ecriture impossible"),
				 "apercu dans un dossier absent", r.CStr());
	}
	// le degre 60,5/256 vaut 60 sur 255 dans le fichier, relu en lineaire
	Value("image : une ligne lue dans un png", "ajouter image t fichier=Build/nktex_banc_degrade.png", 256, 60, 9, 1,
		  0.045186f);
	Value("image : le rouge du quart droit", "ajouter image t fichier=Build/nktex_banc_quart.png", 256, 200, 9, 0, 1.f);
	Value("image : pas de vert dans le rouge", "ajouter image t fichier=Build/nktex_banc_quart.png", 256, 200, 9, 1,
		  0.f);
	{
		NkTexDocument d;
		NkString r;
		NkTexMaps c;
		d.ExecuteText("ajouter image t fichier=Build/absente.png\nrelier t -> sortie.couleur", r);
		Verified(!d.Compute(16, c, &r) && Contains(r, "image illisible"), "image absente : un refus qui la nomme",
				 r.CStr());
	}

	{ // chaque type du catalogue se calcule (sauf image : il lui faut un fichier), borne et raccorde
		for (uint32 i = 0; i < NkTexKindCount(); ++i) {
			const NkTexKind &n = NkTexKindAt(i);
			if (NkString(n.key) == NkString("sortie") || NkString(n.key) == NkString("image"))
				continue;
			NkTexDocument d;
			NkString r, l("ajouter ");
			l.Append(n.key);
			l.Append(" t");
			bool ok = d.Execute(l.CStr(), r);
			NkTexMaps c;
			ok = ok && d.Compute(128, c, &r, true) && d.evaluator.ImageOf(d.FindNode("t"));
			l.Append(" : ");
			l.Append(r);
			Verified(ok, "le type se calcule", l.CStr());
		}
	}

	// ── 2. LE RACCORD, et sa contre-epreuve (--mutation) ─────────────────────
	{
		static const char *const T[] = {"ajouter bruit t", "ajouter cellules t",
										"ajouter bruit g\najouter flou t\nrelier g -> t.entree",
										"ajouter bruit g\najouter bruit h graine=9\najouter deformation t "
										"force=0.1\nrelier g -> t.entree\nrelier h -> t.champ",
										"ajouter forme g\najouter repartition t graine=5\nrelier g -> t.motif"};
		for (const char *x : T) {
			NkTexDocument d;
			NkString r;
			d.ExecuteText(x, r);
			NkTexMaps c;
			d.Compute(256, c, &r, true);
			const NkTexImage *im = d.evaluator.ImageOf(d.FindNode("t"));
			const float32 q = im ? NkTexSeam(*im) : 99.f;
			char b[300];
			NkSnprintf(b, sizeof(b), "%.2f pour %s", (double)q, x);
			Verified(q < 2.f, "raccord sans couture", b);
		}
	}

	// ── 3. LES COMMANDES : refus motives ─────────────────────────────────────
	const char *P = "ajouter bruit b\najouter rampe r\nrelier b -> r";
	Refusal(P, "regler b octaves=40", "un entier de 1 a 8");
	Refusal(P, "regler b octaves=2.5", "un entier de 1 a 8");
	Refusal(P, "regler b octave=3", "Vouliez-vous dire « octaves »");
	Refusal(P, "regler r entree=0.5", "delier d'abord");
	Refusal(P, "regler r lissage=doux", "lineaire|lisse|palier");
	Refusal(P, "regler b octaves=3 graine=-4", "un entier de 0"); // le premier reglage est defait aussi
	Refusal(P, "ajouter bruits", "Vouliez-vous dire « bruit »");
	Refusal(P, "ajouter valeur b", "deja pris");
	Refusal(P, "relier r -> b", "n'a pas d'entree");
	Refusal("ajouter inverser a\najouter inverser b\nrelier a -> b", "relier b -> a", "ne boucle pas");
	Refusal(P, "relier b.bords -> r.entree", "n'a pas de sortie");
	Refusal(P, "retirer sortie", "ne se retire pas");
	Refusal(P, "retirer x", "aucun noeud nomme");
	Refusal(P, "peindre b", "verbe inconnu");
	Refusal(P, "appliquer Cube", "aucune scene");
	Refusal(P, "taille 5000", "16 a 4096");
	Refusal(P, "modele boi", "Vouliez-vous dire « bois »");

	// ── 4. ANNULER ET RETABLIR, octet pour octet, verbe par verbe ────────────
	static const char *const V[] = {"ajouter valeur x valeur=0.3",
									"retirer b",
									"relier b -> r.entree",
									"delier r.entree",
									"regler b octaves=2",
									"Régler b Échelle = 12, octaves = 3",
									"regler b.graine 7",
									"remplacer b cellules",
									"dupliquer r",
									"grouper \"Mon groupe\" b r",
									"renommer b grain",
									"placer b 12.5 -40",
									"ranger",
									"titre Bois clair",
									"taille 512",
									"tuile 0.25",
									"variante graine=3 teinte=30 echelle=2",
									"palette r #102030 #ffeedd #808080",
									"modele lin",
									"nouveau"};
	for (const char *v : V) {
		NkTexDocument d;
		NkString r, t0, t1, t2, t3;
		d.ExecuteText("ajouter bruit b\najouter rampe r\nrelier b -> r\nrelier r -> sortie.couleur", r);
		d.Write(t0);
		const uint32 crans = d.UndoCount();
		const bool ok = d.Execute(v, r);
		d.Write(t1);
		const bool un = d.UndoCount() == crans + 1;
		d.Execute("annuler", r);
		d.Write(t2);
		d.Execute("retablir", r);
		d.Write(t3);
		const bool same = NkString(v) == NkString("relier b -> r.entree"); // rebrancher le meme fil : rien ne bouge
		Verified(ok && un && t0 == t2 && t1 == t3 && (same || !(t0 == t1)), v, t1.CStr());
		// le fichier : relu, il se reecrit a l'identique
		NkTexDocument e;
		NkString e1, err;
		const bool lu = e.Read(t1.CStr(), &err);
		e.Write(e1);
		Verified(lu && e1 == t1, "aller-retour du fichier", lu ? e1.CStr() : err.CStr());
	}
	{ // un lot = un cran ; un refus est situe par sa ligne ; tout ou rien
		NkTexDocument d;
		NkString r, t0, t1;
		d.Write(t0);
		Verified(d.ExecuteText("ajouter bruit a\n# note\nregler a octave=2\najouter bruit c", r) == 1 &&
					 d.UndoCount() == 1 && Contains(r, "ligne 3 : "),
				 "un lot, un cran, une ligne", r.CStr());
		d.Undo();
		d.Write(t1);
		Verified(t0 == t1, "annuler un lot");
		d.ExecuteText("ajouter bruit a\npeindre", r, true);
		d.Write(t1);
		Verified(t0 == t1 && d.UndoCount() == 0, "tout ou rien");
	}
	{ // remplacer garde les liens ; la memoire par noeud ne recalcule que l'aval
		NkTexDocument d;
		NkString r;
		d.ExecuteText("ajouter bruit a\najouter bruit b\najouter math m\nrelier a -> m.a\nrelier b -> m.b\nrelier m -> "
					  "sortie.couleur",
					  r);
		NkTexMaps c;
		d.Compute(64, c);
		const uint32 all = d.evaluator.LastComputed();
		d.Compute(64, c);
		const uint32 zero = d.evaluator.LastComputed();
		d.Execute("regler a octaves=2", r);
		d.Compute(64, c);
		const uint32 aval = d.evaluator.LastComputed();
		char b[96];
		NkSnprintf(b, sizeof(b), "%u puis %u puis %u", all, zero, aval);
		Verified(all == 4 && zero == 0 && aval == 3, "la memoire par noeud", b);
		d.Execute("remplacer a cellules", r);
		Verified(Contains(r, "liens gardes : 1 sur 1"), "remplacer garde les liens", r.CStr());
	}

	// ── 5. LA BIBLIOTHEQUE ───────────────────────────────────────────────────
	for (uint32 i = 0; i < NkTexPresetCount(); ++i) {
		NkTexDocument d;
		NkString r;
		const bool lu = d.Read(NkTexPresetAt(i).text, &r);
		NkTexMaps c;
		const bool ok = lu && d.Compute(256, c, &r);
		const float32 q = ok ? NkTexSeam(c.color) : 99.f, h = ok ? NkTexSeam(c.height) : 99.f;
		char b[500];
		NkSnprintf(b, sizeof(b), "%s : couleur %.2f, hauteur %.2f %s", NkTexPresetAt(i).key, (double)q, (double)h,
				   r.CStr());
		Verified(ok && q < 2.f, "modele", b);
		Dire(b);
	}

	// ── 6. L'IA, SANS MODELE : couche, lecture des reponses, session ─────────
	{
		unsigned n = 0;
		sRed += BenchAINoModel(&n);
		sCase += n;
	}

	// ── 7. LA COPIE DU CANEVAS : ce que la souris fait devient des commandes ──
	{
		unsigned n = 0;
		sRed += BenchGap(&n);
		sCase += n;
		sRed += BenchWorkshop(&n);
		sCase += n;
		sRed += BenchAgent(&n);
		sCase += n;
		sRed += BenchStack(&n);
		sCase += n;
		sRed += BenchSettings(&n);
		sCase += n;
		sRed += BenchNodes(&n);
		sCase += n;
	}

	char b[120];
	NkSnprintf(b, sizeof(b), "BANC TEXTURES : %u cas, %u rouges", sCase, sRed);
	Dire(b);
	return (int)sRed;
}
