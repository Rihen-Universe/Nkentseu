/**
 * @file main.cpp
 * @brief NKIa — LA COMMANDE DE NOS MODÈLES, comme `ollama` (19/12/2026).
 * @details NKIa liste                     les modèles trouvés, leur état et OÙ ils sont ; puis le défaut et pourquoi
 *            NKIa ou                        les dossiers du magasin, dans l'ordre de recherche
 *            NKIa montrer <nom>             le manifeste d'un modèle et ses fichiers résolus
 *            NKIa declarer <nom[:etiquette]> --fichier=<role>=<chemin> [--fichier=...] [--format=gguf|adaptateur|points]
 *                 [--base=nom:etiquette] [--architecture=] [--licence=] [--capacites=] [--moteur=ollama|nkinfer]
 *                 [--priorite=N] [--contexte=N] [--description=] [--magasin=<dossier>]
 *                                           écrit le manifeste ; LIT les fichiers pour leur empreinte, ne les copie JAMAIS
 *            NKIa defaut [<nom>]            dit le défaut ; avec un nom, l'écrit dans reglages.txt
 *            NKIa verifier [<nom>]          relit chaque fichier et compare son empreinte au manifeste
 *
 *          (19/12/2026) LE SERVICE ET LE REPLI :
 *            NKIa servir [--port=N] [--moteur=essai] [--duree=S]
 *                                           le service sur 127.0.0.1:11488 (NK_AI_SERVICE_PORT), protocole d'Ollama ; écrit
 *                                           service.txt, l'efface à l'arrêt (Ctrl+C, NKIa arreter, --duree)
 *            NKIa arreter                   demande l'arrêt au service (service.stop) et attend qu'il ait effacé service.txt
 *            NKIa lancer                    lance `NKIa servir` détaché s'il ne tourne pas (ce que fait une application)
 *            NKIa executer --invite F --sortie F [--modele=X] [--tokens=N] [--contexte=N] [--moteur=essai] [--lancer]
 *            NKIa --invite F --sortie F --modele=X ...      (la même chose : le contrat NK_ProviderKind_Process de nos
 *            applications)
 *                                           la réponse dans F : par le service s'il tourne, sinon le magasin est lu ICI et le
 *                                           moteur appelé ici (le repli). --moteur=essai ou NK_IA_MOTEUR=essai : le moteur
 *                                           d'essai, aucun modèle chargé (les bancs).
 *          Codes : 0 bien ; 1 commande mal formée ; 2 introuvable, incomplet ou empreinte fausse.
 *          La logique vit dans NKConverse/NkConverseStore.h et NkConverseService.h (la même pour toutes nos applications) :
 *          ici, seulement la commande.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKConverse/NkConverseStore.h"
#include "NKConverse/NkConverseService.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#if defined(_WIN32)
#include <windows.h> // SetConsoleOutputCP : les accents s'affichent dans la console
#else
#include <signal.h> // Ctrl+C arrête proprement NKIa servir
#endif

using namespace nkentseu;
using namespace nkentseu::converse;

namespace {
	const char *Option(int argc, char **argv, const char *key) {
		const usize n = strlen(key);
		for (int i = 2; i < argc; ++i)
			if (strncmp(argv[i], key, n) == 0 && argv[i][n] == '=')
				return argv[i] + n + 1;
		return nullptr;
	}

	const char *Argument(int argc, char **argv) {
		for (int i = 2; i < argc; ++i)
			if (strncmp(argv[i], "--", 2) != 0)
				return argv[i];
		return nullptr;
	}

	NkString Size(int64 o) {
		if (o <= 0)
			return NkString("?");
		const char *u = "o";
		int64 d = 1;
		if (o >= 1024LL * 1024 * 1024) {
			u = "Gio";
			d = 1024LL * 1024 * 1024;
		} else if (o >= 1024LL * 1024) {
			u = "Mio";
			d = 1024LL * 1024;
		} else if (o >= 1024) {
			u = "Kio";
			d = 1024;
		}
		char t[48];
		const int64 tenths = (o * 10) / d;
		snprintf(t, sizeof(t), "%lld,%lld %s", static_cast<long long>(tenths / 10), static_cast<long long>(tenths % 10),
				 u);
		return NkString(t);
	}

	int64 TotalSize(const NkAIModel &m) {
		int64 s = 0;
		for (usize i = 0; i < m.files.Size(); ++i)
			s += m.files[i].size;
		return s;
	}

	/// Le fichier principal (poids, sinon adaptateur, sinon le premier) : c'est lui que « OÙ » montre.
	const NkAIModelFile *MainFile(const NkAIModel &m) {
		const NkAIModelFile *f = m.File("poids");
		if (!f)
			f = m.File("adaptateur");
		if (!f && !m.files.Empty())
			f = &m.files[0];
		return f;
	}

	int List() {
		NkVector<NkAIModel> ms;
		NkAISearchModels(ms);
		printf("%-34s %-11s %-8s %-12s %-10s %s\n", "NOM", "FORMAT", "MOTEUR", "SOURCE", "TAILLE", "ÉTAT ET OÙ");
		for (usize i = 0; i < ms.Size(); ++i) {
			const NkAIModel &m = ms[i];
			const NkAIModelFile *f = MainFile(m);
			printf("%-34s %-11s %-8s %-12s %-10s %s%s\n", m.FullName().CStr(), m.format.CStr(),
				   m.engine.Empty() ? "-" : m.engine.CStr(), NkAIStoreSourceName(m.source), Size(TotalSize(m)).CStr(),
				   m.full ? "complet : " : "INCOMPLET : ", m.full ? (f ? f->resolved.CStr() : "") : m.pattern.CStr());
		}
		NkString why;
		const NkString d = NkAIDefaultModel(ms, &why);
		printf("\n%d modèle(s). Défaut : %s (%s)\n", static_cast<int>(ms.Size()), d.Empty() ? "aucun" : d.CStr(),
			   why.CStr());
		return 0;
	}

	int Where() {
		NkVector<NkAIStoreFolder> ds;
		NkAIStoreFolders(ds);
		for (usize i = 0; i < ds.Size(); ++i)
			printf("%d. %-12s %-8s %s\n", static_cast<int>(i + 1), NkAIStoreSourceName(ds[i].source),
				   ds[i].exists ? "présent" : "absent", ds[i].path.CStr());
		// clang-format off
		printf("\nVariables : NK_IA_MODELES (le magasin de l'utilisateur), NK_IA_MODELES_PLUS (dossiers en plus, séparés par ;),\n"
			   "OLLAMA_MODELS, NK_IA_MODELE (le défaut). Fichiers : dossiers.txt et reglages.txt dans le magasin de l'utilisateur.\n");
		// clang-format on
		// (19/12/2026) le service, et la commande du repli
		const NkString s = NkAIServiceAddress();
		printf("\nService : %s\nCommande NKIa (repli des applications) : %s\n",
			   s.Empty() ? "aucun (NKIa servir)" : s.CStr(),
			   NkAINKIaCommand().Empty() ? "introuvable" : NkAINKIaCommand().CStr());
		return 0;
	}

	int Show(const char *name) {
		NkVector<NkAIModel> ms;
		NkAISearchModels(ms);
		const int32 i = NkAIFindModel(ms, name);
		if (i < 0) {
			fprintf(stderr, "REFUS : « %s » introuvable (NKIa liste)\n", name);
			return 2;
		}
		const NkAIModel &m = ms[static_cast<usize>(i)];
		printf("%s\nmanifeste : %s\nsource : %s\nétat : %s%s\n\n", m.FullName().CStr(), m.manifest.CStr(),
			   NkAIStoreSourceName(m.source), m.full ? "complet" : "INCOMPLET : ", m.full ? "" : m.pattern.CStr());
		printf("%s\n", NkAIWriteManifest(m).CStr());
		for (usize k = 0; k < m.files.Size(); ++k)
			printf("%-12s %s %s\n", m.files[k].role.CStr(), m.files[k].present ? "trouvé :" : "ABSENT ",
				   m.files[k].resolved.Empty() ? m.files[k].path.CStr() : m.files[k].resolved.CStr());
		return m.full ? 0 : 2;
	}

	int Declare(int argc, char **argv) {
		const char *name = Argument(argc, argv);
		if (!name) {
			fprintf(stderr, "REFUS : NKIa declarer <nom[:etiquette]> --fichier=<role>=<chemin> ...\n");
			return 1;
		}
		NkAIModel m;
		NkAILabelName(name, m.name, m.label);
		const char *v = nullptr;
		m.format = NkString((v = Option(argc, argv, "--format")) ? v : "gguf");
		if ((v = Option(argc, argv, "--base")))
			m.base = NkString(v);
		if ((v = Option(argc, argv, "--architecture")))
			m.architecture = NkString(v);
		if ((v = Option(argc, argv, "--licence")))
			m.licence = NkString(v);
		if ((v = Option(argc, argv, "--capacites")))
			m.capabilities = NkString(v);
		if ((v = Option(argc, argv, "--moteur")))
			m.engine = NkString(v);
		if ((v = Option(argc, argv, "--description")))
			m.description = NkString(v);
		if ((v = Option(argc, argv, "--priorite")))
			m.priority = atoi(v);
		if ((v = Option(argc, argv, "--contexte")))
			m.context = atoi(v);
		for (int i = 2; i < argc; ++i) {
			if (strncmp(argv[i], "--fichier=", 10) != 0)
				continue;
			const char *r = argv[i] + 10;
			const char *eg = strchr(r, '=');
			if (!eg || eg == r) {
				fprintf(stderr, "REFUS : --fichier=<role>=<chemin> attendu, reçu « %s »\n", argv[i]);
				return 1;
			}
			NkAIModelFile f;
			f.role = NkString(r).SubStr(0, static_cast<NkString::SizeType>(eg - r));
			f.path = NkString(eg + 1);
			m.files.PushBack(f);
		}
		const NkString store = (v = Option(argc, argv, "--magasin")) ? NkString(v) : NkAIUserStore();
		printf("Lecture des fichiers pour leur empreinte (rien n'est copié)...\n");
		NkString err;
		if (!NkAIDeclareModel(m, store, err)) {
			fprintf(stderr, "REFUS : %s\n", err.CStr());
			return 2;
		}
		printf("Déclaré : %s -> %s\n", m.FullName().CStr(), m.manifest.CStr());
		for (usize k = 0; k < m.files.Size(); ++k)
			printf("  %-12s sha256:%s %s\n", m.files[k].role.CStr(), m.files[k].hash.CStr(),
				   Size(m.files[k].size).CStr());
		return 0;
	}

	int Default(const char *name) {
		if (name) {
			NkVector<NkAIModel> ms;
			NkAISearchModels(ms);
			const int32 i = NkAIFindModel(ms, name);
			if (i < 0 || !ms[static_cast<usize>(i)].full) {
				fprintf(stderr, "REFUS : « %s » est %s : le défaut ne change pas\n", name,
						i < 0 ? "introuvable" : "incomplet");
				return 2;
			}
			if (!NkAIWriteDefault(ms[static_cast<usize>(i)].FullName())) {
				fprintf(stderr, "REFUS : reglages.txt non écrit\n");
				return 2;
			}
		}
		NkString why;
		const NkString d = NkAIStoreDefaultModel(&why);
		printf("%s\n(%s)\n", d.Empty() ? "aucun" : d.CStr(), why.CStr());
		return 0;
	}

	int Verify(const char *name) {
		NkVector<NkAIModel> ms;
		NkAISearchModels(ms);
		int fake = 0, seen = 0;
		for (usize i = 0; i < ms.Size(); ++i) {
			const NkAIModel &m = ms[i];
			if (name && NkAIFindModel(ms, name) != static_cast<int32>(i))
				continue;
			for (usize k = 0; k < m.files.Size(); ++k) {
				const NkAIModelFile &f = m.files[k];
				++seen;
				if (!f.present) {
					printf("ABSENT  %s %s\n", m.FullName().CStr(), f.role.CStr());
					++fake;
					continue;
				}
				NkString hex;
				int64 n = 0;
				const bool read = NkSha256File(f.resolved.CStr(), hex, n);
				const bool ok = read && (f.hash.Empty() || hex == f.hash);
				printf("%s %s %s %s\n", ok ? "BON    " : "FAUX   ", m.FullName().CStr(), f.role.CStr(),
					   f.resolved.CStr());
				if (!ok)
					++fake;
			}
		}
		if (name && seen == 0) {
			fprintf(stderr, "REFUS : « %s » introuvable\n", name);
			return 2;
		}
		printf("%d fichier(s), %d faux ou absent(s)\n", seen, fake);
		return fake == 0 ? 0 : 2;
	}

	// ═══ (19/12/2026) LE SERVICE ET LE REPLI ═══
	/// `--cle=valeur` ou `--cle valeur` (le gabarit NK_ProviderKind_Process écrit `--invite "F"`), à partir du premier
	/// argument.
	const char *Value(int argc, char **argv, const char *key) {
		const usize n = strlen(key);
		for (int i = 1; i < argc; ++i) {
			if (strncmp(argv[i], key, n) != 0)
				continue;
			if (argv[i][n] == '=')
				return argv[i] + n + 1;
			if (argv[i][n] == '\0' && i + 1 < argc)
				return argv[i + 1];
		}
		return nullptr;
	}

	bool Present(int argc, char **argv, const char *key) {
		for (int i = 1; i < argc; ++i)
			if (strcmp(argv[i], key) == 0)
				return true;
		return false;
	}

	/// Le moteur d'essai est demandé (les bancs) : --moteur=essai ou NK_IA_MOTEUR=essai.
	bool TestEngineRequested(int argc, char **argv) {
		const char *m = Value(argc, argv, "--moteur");
		const char *e = getenv("NK_IA_MOTEUR");
		return (m && strcmp(m, "essai") == 0) || (e && strcmp(e, "essai") == 0);
	}

	/// Les moteurs de cette commande : l'essai SEUL (bancs), ou le relais d'Ollama puis la commande de nkinfer.
	struct NkIaEngines {
			NkAITestEngine test;
			NkAIOllamaEngine ollama;
			NkAICommandEngine command;

			void Set(NkVector<NkAIEngine *> &out, bool testOnly) {
				out.Clear();
				if (testOnly) {
					out.PushBack(&test);
					return;
				}
				out.PushBack(&ollama);
				out.PushBack(&command);
			}
	};

	NkAtomicBool gStop{false};
#if defined(_WIN32)
	BOOL WINAPI OnCtrl(DWORD) {
		gStop.Store(true);
		return TRUE;
	}
#else
	void OnSignal(int) {
		gStop.Store(true);
	}
#endif

	int Serve(int argc, char **argv) {
		NkIaEngines mo;
		NkAIService svc;
		const bool test = TestEngineRequested(argc, argv);
		mo.Set(svc.engines, test);
		const char *p = Value(argc, argv, "--port");
		if (!p)
			p = getenv("NK_IA_SERVICE_PORT");
		const int port = (p && *p) ? atoi(p) : static_cast<int>(NK_AI_SERVICE_PORT);
		if (port <= 0 || port > 65535) {
			fprintf(stderr, "REFUS : port « %s » hors de 1..65535\n", p ? p : "");
			return 1;
		}
		NkString err;
		if (!svc.Start(static_cast<uint16>(port), err)) {
			fprintf(stderr, "REFUS : %s\n", err.CStr());
			return 2;
		}
		printf("NKIa sert sur %s (%s) ; service.txt : %s\n", svc.Address().CStr(),
			   test ? "moteur d'essai, aucun modèle chargé" : "moteurs : ollama, commande", NkAIServiceFile().CStr());
		NkVector<NkAIModel> ms;
		NkAISearchModels(ms);
		for (usize i = 0; i < ms.Size(); ++i) {
			const NkAIEngine *m = ms[i].full ? svc.Engine(ms[i]) : nullptr;
			printf("  %-34s %s\n", ms[i].FullName().CStr(),
				   !ms[i].full ? "INCOMPLET, non servi"
				   : m		   ? m->Name()
							   : "aucun moteur ne sait le calculer (moteur.<nom> = ... dans reglages.txt)");
		}
		fflush(stdout);
#if defined(_WIN32)
		SetConsoleCtrlHandler(OnCtrl, TRUE);
#else
		signal(SIGINT, OnSignal);
		signal(SIGTERM, OnSignal);
#endif
		const char *durationArg = Value(argc, argv, "--duree");
		const double duration = durationArg ? atof(durationArg) : 0.0;
		NkChrono h;
		while (!gStop.Load() && !svc.StopRequested() && (duration <= 0.0 || h.Elapsed().ToSeconds() < duration))
			NkChrono::Sleep(static_cast<int64>(100));
		svc.Stop();
		printf("NKIa arrêté (%u conversation(s)) ; service.txt effacé.\n", static_cast<unsigned>(svc.Conversations()));
		return 0;
	}

	int Stop() {
		NkString a;
		uint32 pid = 0u;
		if (!NkAIReadServiceFile(a, pid)) {
			printf("Aucun service ne tourne (pas de service.txt).\n");
			return 0;
		}
		if (pid != 0u && !NkAIProcessAlive(pid)) {
			NkFile::Delete(NkAIServiceFile().CStr());
			printf("Aucun service ne tourne : service.txt laissé par un service tué (pid %u), effacé.\n",
				   static_cast<unsigned>(pid));
			return 0;
		}
		const NkString stop = (NkPath(NkAIUserStore().CStr()) / "service.stop").ToString();
		if (!NkFile::WriteAllText(stop.CStr(), "arret demande par NKIa arreter\n")) {
			fprintf(stderr, "REFUS : %s non écrit\n", stop.CStr());
			return 2;
		}
		NkChrono h;
		// On attend que le fichier disparaisse, ou que le processus soit mort (un service tué en route n'efface rien).
		while (NkFile::Exists(NkAIServiceFile().CStr()) && (pid == 0u || NkAIProcessAlive(pid)) &&
			   h.Elapsed().ToSeconds() < 15.0)
			NkChrono::Sleep(static_cast<int64>(100));
		if (NkFile::Exists(NkAIServiceFile().CStr()) && pid != 0u && !NkAIProcessAlive(pid)) {
			NkFile::Delete(NkAIServiceFile().CStr());
			printf("Service %s arrêté (pid %u) ; il avait laissé service.txt, effacé.\n", a.CStr(),
				   static_cast<unsigned>(pid));
			return 0;
		}
		if (NkFile::Exists(NkAIServiceFile().CStr())) {
			fprintf(stderr, "REFUS : le service %s (pid %u) ne s'est pas arrêté en 15 s\n", a.CStr(),
					static_cast<unsigned>(pid));
			return 2;
		}
		printf("Service %s arrêté.\n", a.CStr());
		return 0;
	}

	int Launch() {
		NkString err;
		const NkString a = NkAILaunchService(err, 10000u);
		if (a.Empty()) {
			fprintf(stderr, "REFUS : %s\n", err.CStr());
			return 2;
		}
		printf("Service : %s\n", a.CStr());
		return 0;
	}

	int Execute(int argc, char **argv) {
		const char *prompt = Value(argc, argv, "--invite"), *output = Value(argc, argv, "--sortie");
		if (!prompt || !output) {
			fprintf(stderr, "REFUS : NKIa executer --invite <fichier> --sortie <fichier> [--modele=X]\n");
			return 1;
		}
		if (!NkFile::Exists(prompt)) {
			fprintf(stderr, "REFUS : l'invite %s n'existe pas\n", prompt);
			return 2;
		}
		const NkString text = NkFile::ReadAllText(prompt);
		if (NkFile::Exists(output))
			NkFile::Delete(output);
		const char *v = Value(argc, argv, "--modele");
		NkString name = (v && *v) ? NkString(v) : NkString();
		if (name.Empty())
			name = NkAIStoreDefaultModel();
		if (name.Empty()) {
			fprintf(stderr, "REFUS : aucun modèle demandé (--modele) et aucun défaut dans le magasin (NKIa defaut)\n");
			return 2;
		}
		NkAIServiceRequest d;
		d.model = name;
		NkAIServiceMessage u;
		u.role = NkString("user");
		u.content = text;
		d.messages.PushBack(u);
		if ((v = Value(argc, argv, "--tokens")))
			d.tokens = atoi(v);
		if ((v = Value(argc, argv, "--contexte")))
			d.context = atoi(v);
		// Température 0 par défaut, comme ia_verbe.py que NKIa remplace : une mesure ne mesure pas le hasard.
		v = Value(argc, argv, "--temperature");
		d.temperature = v ? static_cast<float32>(atof(v)) : 0.f;
		const bool test = TestEngineRequested(argc, argv);
		NkString resp, route;
		bool done = false;
		// 1. Le service, s'il tourne (jamais pour le moteur d'essai : un banc ne touche pas un vrai service).
		NkString service = test ? NkString() : NkAIServiceAddress();
		if (service.Empty() && !test && Present(argc, argv, "--lancer")) {
			NkString err;
			service = NkAILaunchService(err, 10000u);
			if (service.Empty())
				fprintf(stderr, "(service non lancé : %s ; repli)\n", err.CStr());
		}
		if (!service.Empty()) {
			NkProviderSettings r;
			r.id = NkString("nos-modeles");
			r.kind = NkProviderKind::NK_ProviderKind_Ollama;
			r.address = service;
			r.model = name;
			if (d.context > 0)
				r.context = d.context;
			if (d.tokens > 0)
				r.maxOutput = d.tokens;
			r.temperature = d.temperature;
			NkAIRequest q;
			NkAIMessage m;
			m.role = NkAIRole::NK_AIRole_User;
			m.text = text;
			q.messages.PushBack(m);
			q.nativeTools = false;
			NkAIResponse rr;
			if (NkAIChat(r, NkString(), q, rr, [](const NkString &) {})) {
				resp = rr.text;
				route = NkString("par le service ") + service;
				done = true;
			} else if (rr.diag != NkAIDiagnosis::NK_AIDiagnosis_No_Server) {
				fprintf(stderr, "REFUS : %s\n", rr.error.CStr());
				return 2;
			}
		}
		// 2. LE REPLI : le magasin lu ici, le moteur appelé ici.
		if (!done) {
			NkIaEngines mo;
			NkVector<NkAIEngine *> ls;
			mo.Set(ls, test);
			NkVector<NkAIModel> ms;
			NkAISearchModels(ms);
			const int32 i = NkAIFindModel(ms, name.CStr());
			if (i < 0 || !ms[static_cast<usize>(i)].full) {
				fprintf(stderr, "REFUS : « %s » est %s (NKIa liste)\n", name.CStr(),
						i < 0 ? "introuvable" : "incomplet");
				return 2;
			}
			const NkAIModel &m = ms[static_cast<usize>(i)];
			NkAIEngine *engine = nullptr;
			for (usize k = 0; k < ls.Size() && !engine; ++k)
				if (ls[k]->Knows(m))
					engine = ls[k];
			if (!engine) {
				fprintf(
					stderr,
					"REFUS : aucun moteur ne sait calculer « %s » (moteur = %s ; moteur.%s = ... dans reglages.txt)\n",
					name.CStr(), m.engine.CStr(), m.engine.CStr());
				return 2;
			}
			NkString err;
			if (!engine->Generate(
					m, d,
					[&](const NkString &t) {
						resp.Append(t);
						return true;
					},
					err)) {
				fprintf(stderr, "REFUS : %s\n", err.CStr());
				return 2;
			}
			route = NkString("sans service, magasin lu par NKIa, moteur ") + engine->Name();
		}
		if (!NkFile::WriteAllText(output, resp.CStr())) {
			fprintf(stderr, "REFUS : la sortie %s n'a pas pu être écrite\n", output);
			return 2;
		}
		printf("%s -> %s (%s)\n", name.CStr(), output, route.CStr());
		return 0;
	}
} // namespace

int main(int argc, char **argv) {
#if defined(_WIN32)
	SetConsoleOutputCP(65001u);
#endif
	const char *c = argc > 1 ? argv[1] : "";
	if (strcmp(c, "liste") == 0 || strcmp(c, "list") == 0)
		return List();
	if (strcmp(c, "ou") == 0)
		return Where();
	if (strcmp(c, "montrer") == 0 || strcmp(c, "show") == 0) {
		const char *n = Argument(argc, argv);
		return n ? Show(n) : 1;
	}
	if (strcmp(c, "declarer") == 0)
		return Declare(argc, argv);
	if (strcmp(c, "defaut") == 0)
		return Default(Argument(argc, argv));
	if (strcmp(c, "verifier") == 0)
		return Verify(Argument(argc, argv));
	// (19/12/2026) le service et le repli
	if (strcmp(c, "servir") == 0 || strcmp(c, "serve") == 0)
		return Serve(argc, argv);
	if (strcmp(c, "arreter") == 0 || strcmp(c, "stop") == 0)
		return Stop();
	if (strcmp(c, "lancer") == 0)
		return Launch();
	if (strcmp(c, "gabarit") == 0) {
		// Ce que lancera une application à gabarit (NKCraft) : NkAIStoreTemplate, tel quel. Vide : elle garde le sien.
		const char *t = Value(argc, argv, "--tokens");
		NkString m;
		const NkString g = NkAIStoreTemplate(t ? atoi(t) : 0, &m);
		printf("%s\n", g.CStr());
		fprintf(stderr, "(défaut du magasin : %s)\n", m.Empty() ? "aucun" : m.CStr());
		return 0;
	}
	if (strcmp(c, "executer") == 0 || strcmp(c, "run") == 0 ||
		(strncmp(c, "--", 2) == 0 && Value(argc, argv, "--invite")))
		return Execute(argc, argv);
	// clang-format off
	printf("NKIa : nos modèles, trouvés comme Ollama trouve les siens.\n"
		   "  NKIa liste | ou | montrer <nom> | declarer <nom> --fichier=<role>=<chemin> ... | defaut [<nom>] | verifier [<nom>]\n"
		   "  NKIa servir [--port=N] [--moteur=essai] | arreter | lancer | executer --invite F --sortie F [--modele=X]\n");
	// clang-format on
	return argc > 1 ? 1 : 0;
}
