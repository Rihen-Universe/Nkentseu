// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Applications/NkTexGrapheBanc/src/agent_jeu.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// UN VRAI MODELE MENE L'ASSISTANT LIBRE : le jeu 4, vingt conversations ecrites avant tout reglage, ou
// une conversation a soi. C'est exactement l'assistant de NKCraft, sans la fenetre.
//
//   NkTexGrapheBanc --agent <modele> <dossier> [numero | "une phrase || une autre"] [carte] [adresse=http://...]
//
// Le modele est servi par Ollama (127.0.0.1), au PROCESSEUR sauf si l'on ecrit « carte ». Pour chaque
// conversation, le dossier recoit une planche (avant en haut, apres en bas ; a plat, puis sur une boule)
// et un journal. PERSONNE N'EST JUGE ICI : une conversation est reussie quand on l'a regardee.

#include "NKNetwork/HTTP/NkHTTPClient.h" // winsock avant windows.h

#include "ia.h"

#include "NKConverse/NkConverseFauxServeur.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkSortie.h"
#include "NKFileSystem/NkFile.h"
#include "NKTexture/NkTexAgentConverse.h"
#include "NKTexture/NkTexRegard.h"
#include "NKTime/NkChrono.h"

using namespace nkentseu;
using namespace nkentseu::textures;

namespace {
#include "agent_jeu4.inl"

	void Dire(const NkString &s) {
		NkFputs(s.CStr(), NkStdStream::NK_StdStream_Output);
		NkFputs("\n", NkStdStream::NK_StdStream_Output);
		NkFflush(NkStdStream::NK_StdStream_Output);
	}
	void Planche(NkTexDocument &avant, NkTexDocument &apres, const char *chemin) {
		NkTexCartes a, b;
		NkTexImage im;
		NkString r;
		if (avant.Calculer(512, a, &r) && apres.Calculer(512, b, &r) && NkTexPlanche(b, &a, 480, im))
			NkTexEcrirePNG(im, chemin, false);
	}
} // namespace

// UN FAUX OLLAMA POUR REGARDER NKCRAFT : des tours ecrits d'avance, au rythme d'un modele qui ecrit. Rien n'est
// charge, rien ne sort de la machine. NKCraft le trouve par NK_IA_DOSSIER (voir captures_agent.sh).
//   NkTexGrapheBanc --faux <port> <secondes> [premier tour : 0 creation, 9 variantes, 11 question, 12 poser et exporter]
int BancFaux(int argc, char **argv) {
	uint32 v[3] = {39701u, 120u, 0u};
	for (int i = 2; i < argc && i < 5; ++i) {
		v[i - 2] = 0u;
		for (const char *p = argv[i]; *p >= '0' && *p <= '9'; ++p)
			v[i - 2] = v[i - 2] * 10u + (uint32)(*p - '0');
	}
	const struct {
			const char *texte, *outil, *arguments;
	} T[] = {
		// « une pierre de lave encore chaude »
		{"Je pars de rien : un bruit pour la roche, puis ses couleurs.", "creer_noeud", "{\"type\":\"bruit\",\"nom\":\"roche\",\"reglages\":{\"echelle_x\":5,\"echelle_y\":5,\"octaves\":5}}"},
		{"", "creer_noeud", "{\"type\":\"rampe\",\"nom\":\"teinte\",\"reglages\":{\"arrets\":[\"#140f0d\",\"#2e211b\",\"#54382a\"]},\"entrees\":{\"entree\":\"roche.valeur\"},\"vers\":[\"sortie.couleur\"]}"},
		{"", "relier", "{\"de\":\"roche.valeur\",\"vers\":\"sortie.hauteur\"}"},
		{"", "regler", "{\"noeud\":\"sortie\",\"reglages\":{\"rugosite\":0.85,\"relief\":10,\"brillance\":2}}"},
		{"", "regler", "{\"noeud\":\"sortie\",\"reglages\":{\"rugosite\":0.85,\"relief\":10}}"},
		{"", "poser_couche", "{\"nom\":\"fissures\",\"motif\":\"craquelures\",\"couleur\":\"#f06a18\",\"quantite\":0.12}"},
		{"", "nommer", "{\"titre\":\"Lave\"}"},
		{"", "regarder", "{}"},
		{"Voilà une roche volcanique presque noire, rugueuse, traversée de fissures orange. Je n'ai pas pu la faire briller dans le noir : ce graphe n'a pas de lumière propre.", nullptr, nullptr},
		// « propose-moi d'autres ambiances »
		{"", "proposer_variantes", "{\"variantes\":[{\"titre\":\"refroidie\",\"commandes\":\"variante lumiere=0.6 saturation=0.4\"},{\"titre\":\"braise\",\"commandes\":\"variante chaleur=0.8 lumiere=1.4\"},{\"titre\":\"cendre\",\"commandes\":\"couche cendre motif=taches couleur=#8d8a86 quantite=0.4\"}]}"},
		{"Trois ambiances : refroidie, braise, ou couverte de cendre. Clique sur celle qui te plaît, ou dis-la-moi.", nullptr, nullptr},
		// « pourquoi elle est si sombre ? »
		{"Parce que ses couleurs vont du noir au brun foncé. Si tu la veux plus claire, dis-le-moi, ou tire le réglage « lumière » à droite.", nullptr, nullptr},
		// « mets-la sur l'objet et donne-moi les images »
		{"", "poser_sur_objet", "{}"},
		{"", "exporter", "{\"taille\":1024}"},
		{"La matière est sur l'objet choisi, et ses images sont dans le projet.", nullptr, nullptr},
	};
	converse::NkFauxServeurIA s;
	converse::NkFauxServeurIA::Modele m;
	m.nom = NkString("modele-de-banc:7b");
	m.outils = true;
	s.modeles.PushBack(m);
	s.pauseMs = 60u;
	for (uint32 i = v[2]; i < (uint32)(sizeof(T) / sizeof(T[0])); ++i) {
		const auto &q = T[i];
		converse::NkFauxServeurIA::Tour t;
		NkString mot;
		for (const char *p = q.texte; *p; ++p) { // mot par mot, comme un modele l'ecrit
			mot.Append(*p);
			if (*p == ' ' || !p[1]) {
				t.morceaux.PushBack(mot);
				mot = NkString();
			}
		}
		if (q.outil) {
			converse::NkAppelOutil a;
			a.nom = NkString(q.outil);
			a.arguments = NkString(q.arguments);
			t.appels.PushBack(a);
		}
		s.Pousser(t);
	}
	if (!s.Demarrer((uint16)v[0]))
		return 1;
	Dire(NkString("faux ") + s.Adresse());
	NkChrono c;
	while (c.Elapsed().ToSeconds() < (float64)v[1])
		NkChrono::Sleep((int64)50);
	char b[60];
	NkSnprintf(b, sizeof(b), "%u requetes", s.Requetes());
	Dire(NkString(b));
	return 0;
}

int BancAgentModele(int argc, char **argv) {
	if (argc < 4) {
		Dire(NkString("usage : NkTexGrapheBanc --agent <modele> <dossier> [numero | \"une phrase || une autre\"] [carte] [adresse=http://127.0.0.1:11434]"));
		return 2;
	}
	const NkString dossier(argv[3]);
	converse::NkReglagesFournisseur reg;
	reg.genre = converse::NkGenreFournisseur::NK_OLLAMA;
	reg.modele = NkString(argv[2]);
	reg.temperature = 0.f;
	reg.contexte = 8192;
	reg.couchesCarte = 0; // au processeur : la carte reste aux rendus
	uint32 seul = 0;
	NkString libre;
	for (int i = 4; i < argc; ++i) {
		const NkString a(argv[i]);
		if (a == NkString("carte"))
			reg.couchesCarte = -1;
		else if (a.StartsWith("adresse="))
			reg.adresse = NkString(argv[i] + 8);
		else if (argv[i][0] >= '0' && argv[i][0] <= '9' && a.Length() < 3u)
			for (const char *p = argv[i]; *p >= '0' && *p <= '9'; ++p)
				seul = seul * 10u + (uint32)(*p - '0');
		else
			libre = a;
	}
	NkVector<converse::NkConverseModeleInfo> modeles;
	NkString motif;
	if (converse::NkIaListerModeles(reg, NkString(), modeles, motif) != converse::NkDiagIA::NK_OK) {
		Dire(NkString("Ollama ne répond pas : ") + motif);
		return 3;
	}
	int32 outils = -1;
	bool vision = false, trouve = false, petit = false;
	for (usize i = 0; i < modeles.Size(); ++i)
		if (modeles[i].nom == reg.modele) {
			outils = modeles[i].outils;
			vision = modeles[i].vision;
			petit = NkTexPetitModele(modeles[i].parametres);
			trouve = true;
		}
	if (!trouve) {
		Dire(NkString("Ollama n'a pas ce modèle : ") + reg.modele);
		return 3;
	}
	const uint32 n = libre.Empty() ? (uint32)(sizeof(kJeu4) / sizeof(kJeu4[0])) : 1u;
	NkString bilan(("modèle " + reg.modele + (vision ? ", qui lit les images" : "") + (outils == 0 ? ", sans appels d'outils" : "") + (petit ? ", petit (outils essentiels)" : "") + "\n").CStr());
	char b[400];
	for (uint32 k = 0; k < n; ++k) {
		if (seul && seul != k + 1u)
			continue;
		const Jeu4 c = libre.Empty() ? kJeu4[k] : Jeu4{"", "", libre.CStr(), ""};
		NkTexAtelier a;
		if (*c.depart)
			a.Choisir(c.depart);
		if (*c.avant)
			(void)a.Jouer(c.avant);
		NkTexDocument avant = a.doc;
		NkTexAgentFil f(a);
		f.reglages = reg;
		f.outilsModele = outils;
		f.agent.outils.images = vision;
		f.agent.reduit = petit;
		NkString journal;
		NkString reste(c.phrases);
		NkChrono t;
		while (!reste.Empty()) {
			const NkString::SizeType ou = reste.Find("||", 0);
			const NkString phrase = ou == NkString::npos ? reste : NkString(reste.CStr(), (usize)ou);
			reste = ou == NkString::npos ? NkString() : NkString(reste.CStr() + ou + 2);
			Dire(NkString("> ") + phrase);
			journal = journal + NkString("> ") + phrase + NkString("\n");
			f.Demander(phrase.CStr());
			usize vues = 0;
			const uint32 crans = a.doc.NbAnnuler();
			while (f.Occupe()) {
				if (!f.Avancer())
					NkChrono::Sleep((int64)15);
				for (; vues < f.agent.Etapes().Size(); ++vues) {
					const NkTexEtape &e = f.agent.Etapes()[vues];
					Dire(NkString("    ") + e.ligne);
					journal = journal + NkString("    ") + e.ligne + NkString("\n        ") + e.outil + NkString(" ") + e.arguments + NkString("\n        => ") + e.resultat + NkString("\n");
				}
			}
			Dire(f.agent.Reponse());
			NkSnprintf(b, sizeof(b), "(%u tours, %u changements, %u refus, %u cran)\n\n", f.agent.Tours(), f.agent.Changements(), f.agent.Refus(), a.doc.NbAnnuler() - crans);
			journal = journal + f.agent.Reponse() + NkString("\n") + NkString(b);
		}
		NkString doc;
		a.doc.Ecrire(doc);
		NkSnprintf(b, sizeof(b), "/jeu4_%02u", k + 1u);
		const NkString base = dossier + NkString(b);
		Planche(avant, a.doc, (base + NkString(".png")).CStr());
		NkFile::WriteAllText((base + NkString(".txt")).CStr(), (journal + NkString("── À L'ŒIL : ") + NkString(c.oeil) + NkString("\n── DOCUMENT\n") + doc).CStr());
		NkSnprintf(b, sizeof(b), "%02u  %.0f s, %llu jetons lus, %llu écrits%s  ", k + 1u, t.Elapsed().ToSeconds(), (unsigned long long)f.jetonsEntree, (unsigned long long)f.jetonsSortie, f.Natifs() ? "" : ", outils en texte");
		bilan = bilan + NkString(b) + NkString(c.phrases) + NkString("\n      à l'œil : ") + NkString(c.oeil) + NkString("\n      il dit : ") + f.agent.Reponse() + NkString("\n");
		Dire(NkString(b));
		NkFile::WriteAllText((dossier + NkString("/bilan.txt")).CStr(), bilan.CStr()); // a chaque conversation : une coupure ne perd rien
	}
	return 0;
}
