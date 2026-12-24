// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// Banc du service de nos modèles (19/12/2026, ilyana-partout-2) : NkConverseService.h, et le repli des applications
// (NkAIApplyStore, NkAIServiceAddress).
// Tout se passe dans un dossier temporaire (nkconverse_service_test_*) : NK_IA_MODELES, NK_IA_MODELES_PLUS et
// OLLAMA_MODELS y sont posés ; rien n'est lu ni écrit chez l'utilisateur. Réseau : 127.0.0.1 seulement. AUCUN modèle
// chargé, aucune carte graphique : le moteur d'essai répond une phrase fixe, Ollama est le faux serveur des bancs.
// Le client est CELUI DE PRODUCTION (NkAIChat, NkAIListModels) : ce qui passe ici passe dans nos applications.
//
// CONTRE-ÉPREUVES : relancer la suite avec NK_IA_MAGASIN_MUTATION = service-garde-fichier, flux-entier, pid-ignore ou
// sans-repli ; chaque valeur doit faire rougir au moins un cas.
// -----------------------------------------------------------------------------
#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKConverse/NkConverseService.h"
#include "NKConverse/NkConverseFakeServer.h"

#include <cstring>

using namespace nkentseu;
using namespace nkentseu::converse;

namespace {
	bool Equals(const NkString &s, const char *expected) {
		return strcmp(s.CStr(), expected) == 0;
	}
	bool Contains(const NkString &s, const char *chunk) {
		return strstr(s.CStr(), chunk) != nullptr;
	}
	NkString JoinPath(const NkString &a, const char *b) {
		return (NkPath(a.CStr()) / b).ToString();
	}
	NkString Prepare(const char *testCase) {
		const NkString r = JoinPath(NkDirectory::GetTempDirectory().ToString(), (NkString("nkconverse_service_test_") + testCase).CStr());
		if (NkDirectory::Exists(r.CStr()))
			NkDirectory::Delete(r.CStr(), true);
		NkDirectory::CreateRecursive(JoinPath(r, "u").CStr());
		env::SetEnvVar("NK_IA_MODELES", JoinPath(r, "u").CStr());
		env::SetEnvVar("NK_IA_MODELES_PLUS", JoinPath(r, "partage").CStr());
		env::SetEnvVar("OLLAMA_MODELS", JoinPath(r, "ollama").CStr());
		env::SetEnvVar("NK_IA_MODELE", "");
		env::SetEnvVar("NK_IA_SERVICE", "");
		env::SetEnvVar("NK_IA_COMMANDE", "");
		return r;
	}
	void Finish(const NkString &r) {
		env::SetEnvVar("NK_IA_MODELES", "");
		env::SetEnvVar("NK_IA_MODELES_PLUS", "");
		env::SetEnvVar("OLLAMA_MODELS", "");
		env::SetEnvVar("NK_IA_COMMANDE", "");
		env::SetEnvVar("NK_IA_OLLAMA", "");
		env::SetEnvVar("NK_IA_MOTEUR_NKINFER", "");
		NkDirectory::Delete(r.CStr(), true);
	}
	void Write(const NkString &path, const char *text) {
		NkDirectory::CreateRecursive(NkPath(path.CStr()).GetParent().ToString().CStr());
		NkFile::WriteAllText(path.CStr(), text);
	}
	/// Un modèle de NOTRE moteur (nkinfer), de petits « poids » de texte, déclaré dans le magasin de l'utilisateur.
	bool Declare(const NkString &r, const char *name, int32 priority, const char *format = "gguf", const char *base = "") {
		const NkString weights = JoinPath(r, (NkString(name) + ".gguf").CStr());
		Write(weights, name);
		NkAIModel m;
		NkAILabelName(name, m.name, m.label);
		m.format = NkString(format);
		m.engine = NkString("nkinfer");
		m.architecture = NkString("gemma4");
		m.priority = priority;
		m.base = NkString(base);
		NkAIModelFile f;
		f.role = NkString(Equals(m.format, "adaptateur") ? "adaptateur" : "poids");
		f.path = weights;
		m.files.PushBack(f);
		NkString err;
		return NkAIDeclareModel(m, JoinPath(r, "u"), err);
	}
	NkProviderSettings ToService(const NkString &address, const char *model) {
		NkProviderSettings f;
		f.id = NkString("nos-modeles");
		f.kind = NkProviderKind::NK_ProviderKind_Ollama;
		f.address = address;
		f.model = NkString(model);
		return f;
	}
	NkAIRequest Question(const char *text) {
		NkAIRequest q;
		NkAIMessage m;
		m.role = NkAIRole::NK_AIRole_User;
		m.text = NkString(text);
		q.messages.PushBack(m);
		q.nativeTools = false;
		return q;
	}
	const NkProviderSettings *Fournisseur(const NkVector<NkProviderSettings> &fs, const char *id) {
		for (usize i = 0; i < fs.Size(); ++i)
			if (Equals(fs[i].id, id))
				return &fs[i];
		return nullptr;
	}
	/// Une requête HTTP brute (le transport de production), pour les chemins que NkAIChat n'emprunte pas.
	NkAIHttpResult Http(const NkString &url, const char *body) {
		NkAIHttpRequest rq;
		rq.post = body != nullptr;
		rq.url = url;
		if (body)
			rq.body = NkString(body);
		rq.timeoutMs = 10000u;
		NkAIHttpResult res;
		NkAIHttp(rq, res);
		return res;
	}
} // namespace

// ── 1. Le protocole d'Ollama, par le client de production ; service.txt écrit puis effacé ──────────────
TEST_CASE(NKConverseService, OllamaAndFileProtocol) {
	const NkString r = Prepare("protocole");
	ASSERT_TRUE(Declare(r, "petit:essai", 100));
	NkAITestEngine test;
	NkAIService svc;
	svc.engines.PushBack(&test);
	NkString err;
	ASSERT_TRUE(svc.Start(0u, err));
	// service.txt : l'adresse et NOTRE pid ; les applications le trouvent.
	NkString a;
	uint32 pid = 0u;
	ASSERT_TRUE(NkAIReadServiceFile(a, pid));
	ASSERT_TRUE(a == svc.Address());
	ASSERT_EQUAL((int)NkAICurrentPid(), (int)pid);
	ASSERT_TRUE(NkAIServiceAddress() == svc.Address());
	// La liste, comme celle d'Ollama.
	NkVector<NkConverseModelInfo> list;
	NkString pattern;
	ASSERT_TRUE(NkAIListModels(ToService(svc.Address(), "petit:essai"), NkString(), list, pattern) == NkAIDiagnosis::NK_AIDiagnosis_OK);
	bool seen = false;
	for (usize i = 0; i < list.Size(); ++i)
		seen = seen || Equals(list[i].name, "petit:essai");
	ASSERT_TRUE(seen);
	// La conversation, en flux : la phrase fixe, en plusieurs morceaux.
	NkAIResponse resp;
	uint32 chunks = 0u;
	ASSERT_TRUE(NkAIChat(ToService(svc.Address(), "petit:essai"), NkString(), Question("Bonjour"), resp,
							 [&](const NkString &) { ++chunks; }));
	ASSERT_TRUE(Equals(resp.text, "Réponse d'essai de petit:essai, sans modèle chargé."));
	ASSERT_TRUE(chunks >= 5u);
	ASSERT_EQUAL(1, (int)test.calls.Load());
	// Un modèle inconnu : le refus d'Ollama, lu comme « modèle absent ».
	NkAIResponse resp2;
	ASSERT_FALSE(NkAIChat(ToService(svc.Address(), "inconnu:x"), NkString(), Question("Bonjour"), resp2,
							  [](const NkString &) {}));
	ASSERT_TRUE(resp2.diag == NkAIDiagnosis::NK_AIDiagnosis_No_Model);
	// /api/generate sans flux, /api/version, /api/show.
	const NkAIHttpResult g = Http(svc.Address() + "/api/generate", "{\"model\":\"petit:essai\",\"prompt\":\"x\",\"stream\":false}");
	ASSERT_EQUAL(200, (int)g.status);
	NkJsonDoc d;
	ASSERT_TRUE(d.Read(g.body));
	ASSERT_TRUE(Equals(d.TextOf(d.Root(), "response"), "Réponse d'essai de petit:essai, sans modèle chargé."));
	ASSERT_TRUE(d.Boolean(d.Member(d.Root(), "done")));
	const NkAIHttpResult v = Http(svc.Address() + "/api/version", nullptr);
	ASSERT_EQUAL(200, (int)v.status);
	ASSERT_TRUE(Contains(v.body, "\"version\""));
	const NkAIHttpResult s = Http(svc.Address() + "/api/show", "{\"model\":\"petit:essai\"}");
	ASSERT_EQUAL(200, (int)s.status);
	ASSERT_TRUE(Contains(s.body, "gemma4"));
	ASSERT_EQUAL(2, (int)svc.Conversations());
	// L'arrêt efface service.txt : les applications ne voient plus de service.
	svc.Stop();
	ASSERT_FALSE(NkFile::Exists(NkAIServiceFile().CStr()));
	ASSERT_TRUE(NkAIServiceAddress().Empty());
	Finish(r);
}

// ── 2. `NKIa arreter` : le fichier service.stop est guetté ─────────────────────────────────────────
TEST_CASE(NKConverseService, StopFile) {
	const NkString r = Prepare("stop");
	NkAITestEngine test;
	NkAIService svc;
	svc.engines.PushBack(&test);
	NkString err;
	ASSERT_TRUE(svc.Start(0u, err));
	ASSERT_FALSE(svc.StopRequested());
	Write(JoinPath(JoinPath(r, "u"), "service.stop"), "stop\n");
	NkChrono h;
	while (!svc.StopRequested() && h.Elapsed().ToSeconds() < 3.0)
		NkChrono::Sleep(static_cast<int64>(20));
	ASSERT_TRUE(svc.StopRequested());
	svc.Stop();
	ASSERT_FALSE(NkFile::Exists(JoinPath(JoinPath(r, "u"), "service.stop").CStr()));
	ASSERT_FALSE(NkFile::Exists(NkAIServiceFile().CStr()));
	Finish(r);
}

// ── 3. Un service.txt laissé par un service tué ne passe pas pour vivant ────────────────────────────
TEST_CASE(NKConverseService, DeadPidIgnored) {
	const NkString r = Prepare("pid");
	const NkString f = JoinPath(JoinPath(r, "u"), "service.txt");
	Write(f, "adresse = http://127.0.0.1:11488\npid = 2147483600\n");
	ASSERT_FALSE(NkAIProcessAlive(2147483600u));
	ASSERT_TRUE(NkAIServiceAddress().Empty());
	Write(f, (NkString("adresse = http://127.0.0.1:11488\npid = ") + servicedetail::FormatInteger(NkAICurrentPid()) + "\n").CStr());
	ASSERT_TRUE(NkAIProcessAlive(NkAICurrentPid()));
	ASSERT_TRUE(Equals(NkAIServiceAddress(), "http://127.0.0.1:11488"));
	// Un service vivant qui n'est pas nous : le démarrage refuse (Windows : le pid 4, le système, toujours vivant).
#if defined(_WIN32)
	Write(f, "adresse = http://127.0.0.1:11488\npid = 4\n");
	NkAIService svc;
	NkString err;
	ASSERT_FALSE(svc.Start(0u, err));
	ASSERT_TRUE(Contains(err, "déjà"));
#endif
	Finish(r);
}

// ── 4. La chaîne de nos applications : réglages lus, Ilyana active par le service, puis par le repli ──────
TEST_CASE(NKConverseService, ApplicationChain) {
	const NkString r = Prepare("chaine");
	const NkString folder = JoinPath(r, "reglages");
	ASSERT_TRUE(Declare(r, "ilyana", 100));
	NkVector<NkProviderSettings> fs;
	NkString active;
	// a. Sans service ni NKIa : listée, pas active (comme avant).
	NkAIReadSettings(folder, fs, active);
	ASSERT_TRUE(Fournisseur(fs, "nos-modeles") != nullptr);
	ASSERT_TRUE(active.Empty());
	// b. Le service tourne : l'application parle à Ilyana par lui, en protocole d'Ollama.
	NkAITestEngine test;
	NkAIService svc;
	svc.engines.PushBack(&test);
	NkString err;
	ASSERT_TRUE(svc.Start(0u, err));
	NkAIReadSettings(folder, fs, active);
	ASSERT_TRUE(Equals(active, "nos-modeles"));
	const NkProviderSettings *n = Fournisseur(fs, "nos-modeles");
	ASSERT_TRUE(n && n->kind == NkProviderKind::NK_ProviderKind_Ollama && n->address == svc.Address());
	NkAIResponse resp;
	ASSERT_TRUE(n && NkAIChat(*n, NkString(), Question("Qui es-tu ?"), resp, [](const NkString &) {}));
	ASSERT_TRUE(Equals(resp.text, "Réponse d'essai de ilyana:latest, sans modèle chargé."));
	svc.Stop();
	// c. Service arrêté, commande NKIa trouvée : le repli (NK_ProviderKind_Process par NKIa), toujours actif.
	const NkString fake = JoinPath(r, "NKIa_faux.exe");
	Write(fake, "pas un vrai programme : seule sa présence compte ici");
	env::SetEnvVar("NK_IA_COMMANDE", fake.CStr());
	NkAIReadSettings(folder, fs, active);
	n = Fournisseur(fs, "nos-modeles");
	ASSERT_TRUE(Equals(active, "nos-modeles"));
	ASSERT_TRUE(n && n->kind == NkProviderKind::NK_ProviderKind_Process && n->address == fake);
	// d. Commande introuvable : retour au comportement d'avant.
	env::SetEnvVar("NK_IA_COMMANDE", JoinPath(r, "absent.exe").CStr());
	NkAIReadSettings(folder, fs, active);
	ASSERT_TRUE(active.Empty());
	Finish(r);
}

// ── 5. Le relais vers Ollama (moteur = ollama), contre le faux Ollama des bancs : aucun modèle chargé ──────
TEST_CASE(NKConverseService, OllamaRelay) {
	const NkString r = Prepare("relais");
	NkFakeAIServer ollama;
	NkFakeAIServer::Model fm;
	fm.name = NkString("qwen-faux:7b");
	fm.tools = false;
	ollama.models.PushBack(fm);
	ollama.pauseMs = 0u;
	ASSERT_TRUE(ollama.Start());
	const char *chunks[3] = {"Je ", "suis ", "Ollama."};
	ollama.PushText(chunks, 3u);
	env::SetEnvVar("NK_IA_OLLAMA", ollama.Address().CStr());
	// Le manifeste d'Ollama, lu tel quel par le magasin.
	const char *hex = "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
	const NkString o = JoinPath(r, "ollama");
	Write(JoinPath(JoinPath(o, "blobs"), (NkString("sha256-") + hex).CStr()), "abc");
	Write(JoinPath(JoinPath(JoinPath(JoinPath(JoinPath(o, "manifests"), "registry.ollama.ai"), "library"), "qwen-faux"), "7b"),
		   (NkString("{\"layers\":[{\"mediaType\":\"application/vnd.ollama.image.model\",\"digest\":\"sha256:") + hex +
			"\",\"size\":3}]}")
			   .CStr());
	NkAIOllamaEngine relay;
	NkAIService svc;
	svc.writeFile = false;
	svc.engines.PushBack(&relay);
	NkString err;
	ASSERT_TRUE(svc.Start(0u, err));
	NkAIResponse resp;
	ASSERT_TRUE(NkAIChat(ToService(svc.Address(), "qwen-faux:7b"), NkString(), Question("Qui es-tu ?"), resp,
							 [](const NkString &) {}));
	ASSERT_TRUE(Equals(resp.text, "Je suis Ollama."));
	ASSERT_TRUE(Contains(ollama.LastRequest(), "Qui es-tu ?"));
	svc.Stop();
	ollama.Stop();
	Finish(r);
}

// ── 6. Le moteur par commande : les trous du gabarit, l'adaptateur et sa base, le format de NKBoltTrain ──────
TEST_CASE(NKConverseService, CommandEngine) {
	const NkString r = Prepare("commande");
	ASSERT_TRUE(Declare(r, "base:e4b", 0));
	ASSERT_TRUE(Declare(r, "ilyana", 100, "adaptateur", "base:e4b"));
	NkVector<NkAIModel> ms;
	NkAISearchModels(ms);
	const int32 i = NkAIFindModel(ms, "ilyana");
	ASSERT_TRUE(i >= 0 && ms[static_cast<usize>(i)].full);
	NkAICommandEngine c;
	ASSERT_FALSE(i >= 0 && c.Knows(ms[static_cast<usize>(i)])); // sans gabarit, il ne sait pas
#if defined(_WIN32)
	// Le « moteur » est cmd : il écrit dans la sortie les chemins qu'il a reçus. Aucun modèle n'est lu.
	env::SetEnvVar("NK_IA_MOTEUR_NKINFER", "cmd.exe /c echo poids={poids} adaptateur={adaptateur} tokens={tokens}> \"{sortie}\"");
	ASSERT_TRUE(i >= 0 && c.Knows(ms[static_cast<usize>(i)]));
	NkAIServiceRequest d;
	d.model = NkString("ilyana");
	NkAIServiceMessage u;
	u.role = NkString("user");
	u.content = NkString("Qui es-tu ?");
	d.messages.PushBack(u);
	d.tokens = 64;
	NkString text, e;
	ASSERT_TRUE(i >= 0 && c.Generate(ms[static_cast<usize>(i)], d, [&](const NkString &t) { text.Append(t); return true; }, e));
	ASSERT_TRUE(Contains(text, "base:e4b.gguf"));
	ASSERT_TRUE(Contains(text, "ilyana.gguf"));
	ASSERT_TRUE(Contains(text, "tokens=64"));
#endif
	// Le format de NKBoltTrain --repondre : une ligne, quatre champs ; la réponse « 1 | ... », « \n » échappés.
	NkAIServiceRequest q;
	NkAIServiceMessage m1, m2, m3;
	m1.role = NkString("user");
	m1.content = NkString("Salut\nça va ?");
	m2.role = NkString("assistant");
	m2.content = NkString("Oui | merci");
	m3.role = NkString("user");
	m3.content = NkString("Qui es-tu ?");
	q.messages.PushBack(m1);
	q.messages.PushBack(m2);
	q.messages.PushBack(m3);
	ASSERT_TRUE(Equals(NkAICommandEngine::Questions(q), "1 | fr | discuter | Salut ça va ? => Oui / merci => Qui es-tu ?\n"));
	ASSERT_TRUE(Equals(NkAICommandEngine::ReadQuestions(NkString("1 | Je suis Ilyana.\\nEt toi ?\n")), "Je suis Ilyana.\nEt toi ?"));
	Finish(r);
}

// ── 8. Les défauts écrits en dur (NKCraft, Unkeny...) passent par le magasin, sans rien casser ────────────
TEST_CASE(NKConverseService, ApplicationDefaults) {
	const NkString r = Prepare("defauts");
	// a. Magasin vide : la constante d'avant, aucun gabarit.
	NkString m;
	ASSERT_TRUE(Equals(NkAIDefaultLocalModel("qwen2.5:7b-instruct"), "qwen2.5:7b-instruct"));
	ASSERT_TRUE(NkAIStoreTemplate(64, &m).Empty());
	ASSERT_TRUE(m.Empty());
	// b. Un défaut servi par Ollama : il remplace la constante ; pas de gabarit (Ollama le sert déjà).
	const char *hex = "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
	const NkString o = JoinPath(r, "ollama");
	Write(JoinPath(JoinPath(o, "blobs"), (NkString("sha256-") + hex).CStr()), "abc");
	Write(JoinPath(JoinPath(JoinPath(JoinPath(JoinPath(o, "manifests"), "registry.ollama.ai"), "library"), "qwen-faux"), "7b"),
		   (NkString("{\"layers\":[{\"mediaType\":\"application/vnd.ollama.image.model\",\"digest\":\"sha256:") + hex +
			"\",\"size\":3}]}")
			   .CStr());
	ASSERT_TRUE(NkAIWriteDefault(NkString("qwen-faux:7b")));
	ASSERT_TRUE(Equals(NkAIDefaultLocalModel("qwen2.5:7b-instruct"), "qwen-faux:7b"));
	ASSERT_TRUE(NkAIStoreTemplate(64, &m).Empty());
	// c. Ilyana (notre moteur) est le défaut : la constante qui part chez Ollama reste (il ne la connaît pas),
	//    l'affichage la nomme, et le gabarit passe par NKIa dès que la commande est trouvée.
	ASSERT_TRUE(Declare(r, "ilyana", 100));
	ASSERT_TRUE(NkAIWriteDefault(NkString("ilyana")));
	ASSERT_TRUE(Equals(NkAIDefaultLocalModel("qwen2.5:7b-instruct"), "qwen2.5:7b-instruct"));
	ASSERT_TRUE(Equals(NkAIDefaultLocalModel("qwen2.5:7b-instruct", false), "ilyana:latest"));
	env::SetEnvVar("NK_IA_COMMANDE", JoinPath(r, "absent.exe").CStr());
	ASSERT_TRUE(NkAIStoreTemplate(64, &m).Empty()); // NKIa introuvable : l'application garde le sien
	const NkString fake = JoinPath(r, "NKIa_faux.exe");
	Write(fake, "seule sa présence compte ici");
	env::SetEnvVar("NK_IA_COMMANDE", fake.CStr());
	const NkString g = NkAIStoreTemplate(64, &m);
	ASSERT_TRUE(Equals(m, "ilyana:latest"));
	ASSERT_TRUE(Contains(g, fake.CStr()));
	ASSERT_TRUE(Contains(g, "--invite \"{invite}\" --sortie \"{sortie}\" --tokens=64"));
	ASSERT_FALSE(Contains(g, "--modele")); // la puce de l'application (NK_IA_MODELE) reste maîtresse
	Finish(r);
}

// ── 9. (19/12/2026, ilyana-partout-3) Le défaut local que le panneau IA du kit reçoit (NkAiConnexionServices) ──────
TEST_CASE(NKConverseService, KitLocalDefault) {
	const NkString r = Prepare("defaut_kit");
	NkString m, a, p;
	// a. Magasin vide : rien, l'application garde son modèle.
	ASSERT_FALSE(NkAILocalDefault(m, a, p));
	ASSERT_TRUE(m.Empty() && a.Empty() && p.Empty());
	// b. Un défaut servi par Ollama : son nom, sans adresse (celle d'Ollama reste à l'application).
	const char *hex = "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
	const NkString o = JoinPath(r, "ollama");
	Write(JoinPath(JoinPath(o, "blobs"), (NkString("sha256-") + hex).CStr()), "abc");
	Write(JoinPath(JoinPath(JoinPath(JoinPath(JoinPath(o, "manifests"), "registry.ollama.ai"), "library"), "qwen-faux"), "7b"),
		   (NkString("{\"layers\":[{\"mediaType\":\"application/vnd.ollama.image.model\",\"digest\":\"sha256:") + hex +
			"\",\"size\":3}]}")
			   .CStr());
	ASSERT_TRUE(NkAIWriteDefault(NkString("qwen-faux:7b")));
	ASSERT_TRUE(NkAILocalDefault(m, a, p));
	ASSERT_TRUE(Equals(m, "qwen-faux:7b") && Equals(p, "ollama") && a.Empty());
	// c. Ilyana (notre moteur), NKIa introuvable : rien (le kit garde le modèle d'avant).
	ASSERT_TRUE(Declare(r, "ilyana", 100));
	ASSERT_TRUE(NkAIWriteDefault(NkString("ilyana")));
	env::SetEnvVar("NK_IA_COMMANDE", JoinPath(r, "absent.exe").CStr());
	ASSERT_FALSE(NkAILocalDefault(m, a, p));
	// d. NKIa trouvé, service arrêté : « a-lancer », au port de notre service.
	const NkString fake = JoinPath(r, "NKIa_faux.exe");
	Write(fake, "seule sa présence compte ici");
	env::SetEnvVar("NK_IA_COMMANDE", fake.CStr());
	ASSERT_TRUE(NkAILocalDefault(m, a, p));
	ASSERT_TRUE(Equals(m, "ilyana:latest") && Equals(p, "a-lancer") && Equals(a, "http://127.0.0.1:11488"));
	// e. Le service tourne : son adresse ; une adresse hors de 127.0.0.1 n'est jamais crue.
	env::SetEnvVar("NK_IA_SERVICE", "http://127.0.0.1:11999");
	ASSERT_TRUE(NkAILocalDefault(m, a, p));
	ASSERT_TRUE(Equals(p, "service") && Equals(a, "http://127.0.0.1:11999"));
	env::SetEnvVar("NK_IA_SERVICE", "http://192.168.1.20:11488");
	ASSERT_TRUE(NkAILocalDefault(m, a, p));
	ASSERT_TRUE(Equals(p, "a-lancer"));
	env::SetEnvVar("NK_IA_SERVICE", "");
	Finish(r);
}

// ── 7. L'isolement des bancs : un dossier de réglages à part, sans NK_IA_MODELES => un magasin JETABLE ──────
TEST_CASE(NKConverseService, BenchIsolation) {
	const NkString r = Prepare("isolement");
	env::SetEnvVar("NK_IA_MODELES", "");
	env::SetEnvVar("NK_IA_MODELE", "ilyana"); // un défaut posé sur la machine : le banc ne le voit pas
	const NkString folder = JoinPath(r, "banc_reglages");
	NkVector<NkProviderSettings> fs;
	NkString active;
	NkAIReadSettings(folder, fs, active);
	ASSERT_TRUE(NkAIUserStore() == JoinPath(folder, "modeles"));
	ASSERT_TRUE(storedetail::Env("NK_IA_MODELE").Empty());
	ASSERT_EQUAL(4, (int)fs.Size());
	// Le dossier de l'utilisateur (nos applications) n'isole rien : rien n'est lu ici, seul l'environnement compte.
	env::SetEnvVar("NK_IA_MODELES", "");
	NkAIIsolateStore(NkAIUserFolder());
	ASSERT_TRUE(storedetail::Env("NK_IA_MODELES").Empty());
	// Un NK_IA_MODELES déjà posé par le banc est respecté.
	env::SetEnvVar("NK_IA_MODELES", JoinPath(r, "u").CStr());
	NkAIIsolateStore(folder);
	ASSERT_TRUE(NkAIUserStore() == JoinPath(r, "u"));
	Finish(r);
}
