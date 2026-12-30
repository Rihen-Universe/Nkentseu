/**
 * @file main.cpp
 * @brief NkExplique, l'outil des vidéos explicatives de Rihen.
 * @details POURQUOI (24/12/2026) : Rodolf veut des vidéos explicatives courtes (objets 3D sobres sur fond sombre, vues
 *          éclatées, mots surlignés un à un, cartes de code, pastilles) RENDUES PAR NOTRE MOTEUR, pour présenter nos logiciels,
 *          en deux formats : vertical (réseaux courts) et horizontal (YouTube). Un gabarit texte décrit la vidéo ; l'atelier
 *          de NKCraft rend les images 3D (une vue par image) ; cet outil compose le reste et encode le film (NkH264Encoder).
 *
 *          USAGE (toujours depuis la racine de Nkentseu) :
 *            NkExplique --formats <gabarit>                        les formats déclarés, un par ligne
 *            NkExplique --preparer <gabarit> <travail> [--format=<nom>] [--pas=<n>]
 *                       écrit <travail>/atelier.txt et <travail>/atelier.env (la course de l'atelier de NKCraft) ; --pas=<n> :
 *                       une vue toutes les n images (un aperçu)
 *            NkExplique --monter <gabarit> <travail> [--format=<nom>] [--sans-3d] [--images=<dossier>] [--planche=<png>]
 *                       [--seule=<image>] [--sans-mp4]
 *                       compose chaque image et encode le .mp4 (le nom du film reçoit _<format> s'il y en a plusieurs)
 *            NkExplique --projeter <gabarit> <image> x y z [--format=<nom>]
 *                       le pixel où tombe le point (x, y, z) du document à cette image (le banc de projection le compare au
 *                       rendu réel de l'atelier)
 *            NkExplique --banc=<dossier>                           le banc (0 = vert) ; contre-épreuves : NK_EXPLIQUE_MUTATION
 *
 *          Le script tools/rendre.sh enchaîne le tout pour chaque format. Sans libc ni std:: : NkSortie, NkFile, NKMath.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NkExpliqueComposition.h"
#include "NkExpliqueGabarit.h"
#include "NkExpliqueTemps.h"

#include "NKCore/Text/NkOutput.h"

using namespace nkentseu;
using namespace nkentseu::explique;

namespace nkentseu {
	namespace explique {
		int32 Banc(const char *dossier); // NkExpliqueBanc.cpp
	}
} // namespace nkentseu

namespace {

	bool Commence(const char *s, const char *debut) {
		while (*debut && *s == *debut) {
			++s;
			++debut;
		}
		return *debut == 0;
	}

	bool Egal(const char *a, const char *b) {
		while (*a && *a == *b) {
			++a;
			++b;
		}
		return *a == *b;
	}

	int32 Entier(const char *s) {
		int32 v = 0;
		bool neg = false;
		if (*s == '-') {
			neg = true;
			++s;
		}
		while (*s >= '0' && *s <= '9')
			v = v * 10 + (*s++ - '0');
		return neg ? -v : v;
	}

	int32 Usage() {
		NkPrintfOutput(
			"usage : NkExplique --formats <gabarit>\n"
			// clang-format off
					   "        NkExplique --preparer <gabarit> <travail> [--format=<nom>] [--pas=<n>]\n"
					   "        NkExplique --monter <gabarit> <travail> [--format=<nom>] [--sans-3d] [--images=<dossier>]\n"
					   "                   [--planche=<png>] [--seule=<image>] [--sans-mp4]\n"
					   "        NkExplique --projeter <gabarit> <image> x y z [--format=<nom>]\n"
					   "        NkExplique --banc=<dossier>\n");
		// clang-format on
		return 1;
	}

} // namespace

int main(int argc, char **argv) {
	if (argc < 2)
		return Usage();
	if (Commence(argv[1], "--banc="))
		return Banc(argv[1] + 7);
	// les options communes
	const char *format = nullptr;
	int32 pas = 1; // --pas=<n> : un aperçu, une vue 3D toutes les n images
	OptionsMontage o;
	NkVector<const char *> pos; // les arguments sans « -- »
	for (int32 i = 2; i < argc; ++i) {
		const char *a = argv[i];
		if (Commence(a, "--format="))
			format = a + 9;
		else if (Egal(a, "--sans-3d"))
			o.sans3D = true;
		else if (Egal(a, "--sans-mp4"))
			o.encoder = false;
		else if (Commence(a, "--images="))
			o.images = NkString(a + 9);
		else if (Commence(a, "--planche="))
			o.planche = NkString(a + 10);
		else if (Commence(a, "--seule="))
			o.seule = Entier(a + 8);
		else if (Commence(a, "--pas="))
			pas = Entier(a + 6);
		else if (a[0] == '-' && a[1] == '-') {
			NkPrintfOutput("[NkExplique] option inconnue : %s\n", a);
			return Usage();
		} else
			pos.PushBack(a);
	}
	if (pos.Size() < 1)
		return Usage();
	Gabarit g;
	NkString err;
	if (!LireGabarit(pos[0], g, err, format)) {
		NkPrintfOutput("[NkExplique] ECHEC : gabarit %s refuse : %s\n", pos[0], err.CStr());
		return 1;
	}
	if (Egal(argv[1], "--formats")) {
		for (usize k = 0; k < g.formats.Size(); ++k)
			NkPrintfOutput("%s %d %d %d\n", g.formats[k].nom, g.formats[k].l, g.formats[k].h, g.formats[k].ips);
		return 0;
	}
	NkPrintfOutput("[NkExplique] gabarit %s : format %s %dx%d a %d ips, %d plan(s), %d image(s)\n", pos[0], g.format,
				   g.l, g.h, g.ips, (int)g.plans.Size(), ImagesTotales(g));
	if (Egal(argv[1], "--preparer")) {
		if (pos.Size() < 2)
			return Usage();
		if (!EcrireListeAtelier(g, pos[1], err, pas)) {
			NkPrintfOutput("[NkExplique] ECHEC : %s\n", err.CStr());
			return 2;
		}
		return 0;
	}
	if (Egal(argv[1], "--monter")) {
		if (pos.Size() < 2)
			return Usage();
		return Monter(g, pos[1], o);
	}
	if (Egal(argv[1], "--projeter")) {
		float32 p[3];
		if (pos.Size() < 5 || !LireNombre(pos[2], p[0]) || !LireNombre(pos[3], p[1]) || !LireNombre(pos[4], p[2]))
			return Usage();
		const Instant in = InstantDe(g, Entier(pos[1]));
		const Plan &pl = g.plans[(usize)in.plan];
		if (pl.groupe < 0) {
			NkPrintfOutput("[NkExplique] ECHEC : l'image %s est dans un plan sans scene\n", pos[1]);
			return 2;
		}
		float32 oe[3], ci[3], fo = 50.f, x = 0.f, y = 0.f;
		CameraA(g.groupes[(usize)pl.groupe], in.t, oe, ci, fo);
		if (!Projeter(oe, ci, fo, g.l, g.h, p, x, y)) {
			NkPrintfOutput("[NkExplique] ECHEC : le point est derriere l'oeil\n");
			return 2;
		}
		NkPrintfOutput("PROJECTION %.2f %.2f\n", (double)x, (double)y);
		return 0;
	}
	return Usage();
}
