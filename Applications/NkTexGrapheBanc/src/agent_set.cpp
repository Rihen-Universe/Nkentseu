/**
 * @file agent_set.cpp
 * @brief @File    Applications/NkTexGrapheBanc/src/agent_set.cpp
 * @details UN VRAI MODELE MENE L'ASSISTANT LIBRE : le jeu 4, vingt conversations ecrites avant tout reglage, ou
 *          une conversation a soi. C'est exactement l'assistant de NKCraft, sans la fenetre.
 *
 *            NkTexGrapheBanc --agent <modele> <dossier> [numero | "une phrase || une autre"] [carte] [adresse=http://...]
 *
 *          Le modele est servi par Ollama (127.0.0.1), au PROCESSEUR sauf si l'on ecrit « carte ». Pour chaque
 *          conversation, le dossier recoit une planche (avant en haut, apres en bas ; a plat, puis sur une boule)
 *          et un journal. PERSONNE N'EST JUGE ICI : une conversation est reussie quand on l'a regardee.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKNetwork/HTTP/NkHTTPClient.h" // winsock avant windows.h

#include "ai.h"

#include "NKConverse/NkConverseFakeServer.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h"
#include "NKFileSystem/NkFile.h"
#include "NKTexture/NkTexAgentConverse.h"
#include "NKTexture/NkTexLook.h"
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

	void Planche(NkTexDocument &before, NkTexDocument &after, const char *path) {
		NkTexMaps a, b;
		NkTexImage im;
		NkString r;
		if (before.Compute(512, a, &r) && after.Compute(512, b, &r) && NkTexSheet(b, &a, 480, im))
			NkTexWritePNG(im, path, false);
	}
} // namespace

// UN FAUX OLLAMA POUR REGARDER NKCRAFT : des tours ecrits d'avance, au rythme d'un modele qui ecrit. Rien n'est
// charge, rien ne sort de la machine. NKCraft le trouve par NK_IA_DOSSIER (voir captures_agent.sh).
//   NkTexGrapheBanc --faux <port> <secondes> [premier tour : 0 creation, 9 variantes, 11 question, 12 poser et
//   exporter]
int BenchFake(int argc, char **argv) {
	uint32 v[3] = {39701u, 120u, 0u};
	for (int i = 2; i < argc && i < 5; ++i) {
		v[i - 2] = 0u;
		for (const char *p = argv[i]; *p >= '0' && *p <= '9'; ++p)
			v[i - 2] = v[i - 2] * 10u + (uint32)(*p - '0');
	}

	const struct {
			const char *text, *outil, *arguments;
	} T[] = {
		// « une pierre de lave encore chaude »
		{"Je pars de rien : un bruit pour la roche, puis ses couleurs.", "creer_noeud",
		 "{\"type\":\"bruit\",\"nom\":\"roche\",\"reglages\":{\"echelle_x\":5,\"echelle_y\":5,\"octaves\":5}}"},
		{"", "creer_noeud",
		 "{\"type\":\"rampe\",\"nom\":\"teinte\",\"reglages\":{\"arrets\":[\"#140f0d\",\"#2e211b\",\"#54382a\"]},"
		 "\"entrees\":{\"entree\":\"roche.valeur\"},\"vers\":[\"sortie.couleur\"]}"},
		{"", "relier", "{\"de\":\"roche.valeur\",\"vers\":\"sortie.hauteur\"}"},
		{"", "regler", "{\"noeud\":\"sortie\",\"reglages\":{\"rugosite\":0.85,\"relief\":10,\"brillance\":2}}"},
		{"", "regler", "{\"noeud\":\"sortie\",\"reglages\":{\"rugosite\":0.85,\"relief\":10}}"},
		{"", "poser_couche",
		 "{\"nom\":\"fissures\",\"motif\":\"craquelures\",\"couleur\":\"#f06a18\",\"quantite\":0.12}"},
		{"", "nommer", "{\"titre\":\"Lave\"}"},
		{"", "regarder", "{}"},
		{"Voilà une roche volcanique presque noire, rugueuse, traversée de fissures orange. Je n'ai pas pu la faire "
		 "briller dans le noir : ce graphe n'a pas de lumière propre.",
		 nullptr, nullptr},
		// « propose-moi d'autres ambiances »
		{"", "proposer_variantes",
		 "{\"variantes\":[{\"titre\":\"refroidie\",\"commandes\":\"variante lumiere=0.6 "
		 "saturation=0.4\"},{\"titre\":\"braise\",\"commandes\":\"variante chaleur=0.8 "
		 "lumiere=1.4\"},{\"titre\":\"cendre\",\"commandes\":\"couche cendre motif=taches couleur=#8d8a86 "
		 "quantite=0.4\"}]}"},
		{"Trois ambiances : refroidie, braise, ou couverte de cendre. Clique sur celle qui te plaît, ou dis-la-moi.",
		 nullptr, nullptr},
		// « pourquoi elle est si sombre ? »
		{"Parce que ses couleurs vont du noir au brun foncé. Si tu la veux plus claire, dis-le-moi, ou tire le réglage "
		 "« lumière » à droite.",
		 nullptr, nullptr},
		// « mets-la sur l'objet et donne-moi les images »
		{"", "poser_sur_objet", "{}"},
		{"", "exporter", "{\"taille\":1024}"},
		{"La matière est sur l'objet choisi, et ses images sont dans le projet.", nullptr, nullptr},
	};

	converse::NkFakeAIServer s;
	converse::NkFakeAIServer::Model m;
	m.name = NkString("modele-de-banc:7b");
	m.tools = true;
	s.models.PushBack(m);
	s.pauseMs = 60u;
	for (uint32 i = v[2]; i < (uint32)(sizeof(T) / sizeof(T[0])); ++i) {
		const auto &q = T[i];
		converse::NkFakeAIServer::Turn t;
		NkString mot;
		for (const char *p = q.text; *p; ++p) { // mot par mot, comme un modele l'ecrit
			mot.Append(*p);
			if (*p == ' ' || !p[1]) {
				t.chunks.PushBack(mot);
				mot = NkString();
			}
		}
		if (q.outil) {
			converse::NkToolCall a;
			a.name = NkString(q.outil);
			a.arguments = NkString(q.arguments);
			t.calls.PushBack(a);
		}
		s.Push(t);
	}
	if (!s.Start((uint16)v[0]))
		return 1;
	Dire(NkString("faux ") + s.Address());
	NkChrono c;
	while (c.Elapsed().ToSeconds() < (float64)v[1])
		NkChrono::Sleep((int64)50);
	char b[60];
	NkSnprintf(b, sizeof(b), "%u requetes", s.Requests());
	Dire(NkString(b));
	return 0;
}

int BenchAgentModel(int argc, char **argv) {
	if (argc < 4) {
		Dire(NkString("usage : NkTexGrapheBanc --agent <modele> <dossier> [numero | \"une phrase || une autre\"] "
					  "[carte] [adresse=http://127.0.0.1:11434]"));
		return 2;
	}
	const NkString dossier(argv[3]);
	converse::NkProviderSettings reg;
	reg.kind = converse::NkProviderKind::NK_ProviderKind_Ollama;
	reg.model = NkString(argv[2]);
	reg.temperature = 0.f;
	reg.context = 8192;
	reg.gpuLayers = 0; // au processeur : la carte reste aux rendus
	uint32 single = 0;
	NkString free;
	for (int i = 4; i < argc; ++i) {
		const NkString a(argv[i]);
		if (a == NkString("carte"))
			reg.gpuLayers = -1;
		else if (a.StartsWith("adresse="))
			reg.address = NkString(argv[i] + 8);
		else if (argv[i][0] >= '0' && argv[i][0] <= '9' && a.Length() < 3u)
			for (const char *p = argv[i]; *p >= '0' && *p <= '9'; ++p)
				single = single * 10u + (uint32)(*p - '0');
		else
			free = a;
	}
	NkVector<converse::NkConverseModelInfo> modeles;
	NkString pattern;
	if (converse::NkAIListModels(reg, NkString(), modeles, pattern) != converse::NkAIDiagnosis::NK_AIDiagnosis_OK) {
		Dire(NkString("Ollama ne répond pas : ") + pattern);
		return 3;
	}
	int32 outils = -1;
	bool vision = false, found = false, little = false;
	for (usize i = 0; i < modeles.Size(); ++i)
		if (modeles[i].name == reg.model) {
			outils = modeles[i].tools;
			vision = modeles[i].vision;
			little = NkTexSmallModel(modeles[i].parameters);
			found = true;
		}
	if (!found) {
		Dire(NkString("Ollama n'a pas ce modèle : ") + reg.model);
		return 3;
	}
	const uint32 n = free.Empty() ? (uint32)(sizeof(kJeu4) / sizeof(kJeu4[0])) : 1u;
	NkString stats(("modèle " + reg.model + (vision ? ", qui lit les images" : "") +
					(outils == 0 ? ", sans appels d'outils" : "") + (little ? ", petit (outils essentiels)" : "") +
					"\n")
					   .CStr());
	char b[400];
	for (uint32 k = 0; k < n; ++k) {
		if (single && single != k + 1u)
			continue;
		const Jeu4 c = free.Empty() ? kJeu4[k] : Jeu4{"", "", free.CStr(), ""};
		NkTexWorkshop a;
		if (*c.depart)
			a.ChoosePreset(c.depart);
		if (*c.before)
			(void)a.Apply(c.before);
		NkTexDocument before = a.doc;
		NkTexAgentThread f(a);
		f.settings = reg;
		f.toolsModel = outils;
		f.agent.tools.images = vision;
		f.agent.reduced = little;
		NkString log;
		NkString rest(c.phrases);
		NkChrono t;
		while (!rest.Empty()) {
			const NkString::SizeType ou = rest.Find("||", 0);
			const NkString phrase = ou == NkString::npos ? rest : NkString(rest.CStr(), (usize)ou);
			rest = ou == NkString::npos ? NkString() : NkString(rest.CStr() + ou + 2);
			Dire(NkString("> ") + phrase);
			log = log + NkString("> ") + phrase + NkString("\n");
			f.Ask(phrase.CStr());
			usize views = 0;
			const uint32 crans = a.doc.UndoCount();
			while (f.Busy()) {
				if (!f.Advance())
					NkChrono::Sleep((int64)15);
				for (; views < f.agent.Steps().Size(); ++views) {
					const NkTexStep &e = f.agent.Steps()[views];
					Dire(NkString("    ") + e.line);
					log = log + NkString("    ") + e.line + NkString("\n        ") + e.tool + NkString(" ") +
						  e.arguments + NkString("\n        => ") + e.result + NkString("\n");
				}
			}
			Dire(f.agent.Answer());
			NkSnprintf(b, sizeof(b), "(%u tours, %u changements, %u refus, %u cran)\n\n", f.agent.Turns(),
					   f.agent.Changes(), f.agent.Refusal(), a.doc.UndoCount() - crans);
			log = log + f.agent.Answer() + NkString("\n") + NkString(b);
		}
		NkString doc;
		a.doc.Write(doc);
		NkSnprintf(b, sizeof(b), "/jeu4_%02u", k + 1u);
		const NkString base = dossier + NkString(b);
		Planche(before, a.doc, (base + NkString(".png")).CStr());
		NkFile::WriteAllText(
			(base + NkString(".txt")).CStr(),
			(log + NkString("── À L'ŒIL : ") + NkString(c.oeil) + NkString("\n── DOCUMENT\n") + doc).CStr());
		NkSnprintf(b, sizeof(b), "%02u  %.0f s, %llu jetons lus, %llu écrits%s  ", k + 1u, t.Elapsed().ToSeconds(),
				   (unsigned long long)f.tokensInput, (unsigned long long)f.tokensOutput,
				   f.Native() ? "" : ", outils en texte");
		stats = stats + NkString(b) + NkString(c.phrases) + NkString("\n      à l'œil : ") + NkString(c.oeil) +
				NkString("\n      il dit : ") + f.agent.Answer() + NkString("\n");
		Dire(NkString(b));
		NkFile::WriteAllText((dossier + NkString("/bilan.txt")).CStr(),
							 stats.CStr()); // a chaque conversation : une coupure ne perd rien
	}
	return 0;
}
