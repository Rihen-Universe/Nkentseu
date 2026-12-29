// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// Banc du magasin de modèles (19/12/2026) : NkConverseFingerprint.h et NkConverseStore.h.
// Tout se passe dans un dossier temporaire (nkconverse_magasin_test_*) : NK_IA_MODELES, NK_IA_MODELES_PLUS et
// OLLAMA_MODELS y sont posés ; rien n'est lu ni écrit chez l'utilisateur, aucun réseau, aucune carte graphique.
// Les « poids » sont de petits fichiers de texte.
//
// CONTRE-ÉPREUVES : relancer la suite avec NK_IA_MAGASIN_MUTATION = sha-faux, sans-blobs, taille-ignoree,
// priorite-ignoree, dernier-gagne ou sans-plus ; chaque valeur doit faire rougir au moins un cas.
// -----------------------------------------------------------------------------
#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKConverse/NkConverseStore.h"
#include "NKConverse/NkConverseProviders.h" // NkAIReadSettings et NkAIApplyStore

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

	/// Un dossier temporaire neuf, et l'environnement du magasin posé dedans.
	NkString Prepare(const char *testCase) {
		const NkString r = JoinPath(NkDirectory::GetTempDirectory().ToString(),
									(NkString("nkconverse_magasin_test_") + testCase).CStr());
		if (NkDirectory::Exists(r.CStr()))
			NkDirectory::Delete(r.CStr(), true);
		NkDirectory::CreateRecursive(r.CStr());
		NkDirectory::CreateRecursive(JoinPath(r, "u").CStr());
		env::SetEnvVar("NK_IA_MODELES", JoinPath(r, "u").CStr());
		env::SetEnvVar("NK_IA_MODELES_PLUS", JoinPath(r, "partage").CStr());
		env::SetEnvVar("OLLAMA_MODELS", JoinPath(r, "ollama").CStr());
		env::SetEnvVar("NK_IA_MODELE", "");
		return r;
	}

	void Finish(const NkString &r) {
		env::SetEnvVar("NK_IA_MODELES", "");
		env::SetEnvVar("NK_IA_MODELES_PLUS", "");
		env::SetEnvVar("OLLAMA_MODELS", "");
		env::SetEnvVar("NK_IA_MODELE", "");
		NkDirectory::Delete(r.CStr(), true);
	}

	void Write(const NkString &path, const char *text) {
		const NkString d = NkPath(path.CStr()).GetParent().ToString();
		NkDirectory::CreateRecursive(d.CStr());
		NkFile::WriteAllText(path.CStr(), text);
	}

	/// Un modèle à un fichier de poids externe ; déclaré dans `magasin`.
	bool Declare(const NkString &store, const char *name, const NkString &weights, const char *format, int32 priority,
				 const char *base = "") {
		NkAIModel m;
		NkAILabelName(name, m.name, m.label);
		m.format = NkString(format);
		m.priority = priority;
		m.base = NkString(base);
		NkAIModelFile f;
		f.role = NkString(Equals(m.format, "adaptateur") ? "adaptateur" : "poids");
		f.path = weights;
		m.files.PushBack(f);
		NkString err;
		return NkAIDeclareModel(m, store, err);
	}
} // namespace

// ── L'empreinte : les vecteurs du NIST (FIPS 180-4), et un fichier lu par morceaux ─────────────
TEST_CASE(NKConverseStore, Sha256Vectors) {
	ASSERT_TRUE(Equals(NkSha256Text("", 0), "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"));
	ASSERT_TRUE(Equals(NkSha256Text("abc", 3), "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
	const char *m448 = "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
	ASSERT_TRUE(
		Equals(NkSha256Text(m448, strlen(m448)), "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1"));
	// Un million de « a », donné par morceaux de 1000 : le flux et le remplissage partiel des blocs.
	char thousand[1000];
	for (int32 i = 0; i < 1000; ++i)
		thousand[i] = 'a';
	NkSha256Stream s;
	s.Start();
	for (int32 i = 0; i < 1000; ++i)
		s.Add(thousand, 1000);
	uint8 d[32];
	s.Finish(d);
	ASSERT_TRUE(Equals(NkSha256Hex(d), "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0"));
}

TEST_CASE(NKConverseStore, Sha256File) {
	const NkString r = Prepare("sha");
	const NkString f = JoinPath(r, "abc.bin");
	Write(f, "abc");
	NkString hex;
	int64 n = 0;
	ASSERT_TRUE(NkSha256File(f.CStr(), hex, n));
	ASSERT_EQUAL(3, (int)n);
	ASSERT_TRUE(Equals(hex, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
	ASSERT_FALSE(NkSha256File(JoinPath(r, "absent.bin").CStr(), hex, n));
	Finish(r);
}

// ── Les dossiers : l'ordre, le partagé (variable ET dossiers.txt), sans doublon ─────────────
TEST_CASE(NKConverseStore, FolderOrderAndShared) {
	const NkString r = Prepare("dossiers");
	Write(JoinPath(JoinPath(r, "u"), "dossiers.txt"),
		  (NkString("# un partage reseau\n") + JoinPath(r, "reseau") + "\n" + JoinPath(r, "partage") + "\n").CStr());
	NkVector<NkAIStoreFolder> ds;
	NkAIStoreFolders(ds);
	ASSERT_TRUE(ds.Size() >= 5);
	if (ds.Size() < 5) {
		Finish(r);
		return;
	}
	ASSERT_TRUE(ds[0].source == NkAIStoreSource::NK_AIStoreSource_User);
	ASSERT_TRUE(Contains(ds[0].path, "nkconverse_magasin_test_dossiers"));
	ASSERT_TRUE(ds[1].source == NkAIStoreSource::NK_AIStoreSource_Extra);
	ASSERT_TRUE(Contains(ds[1].path, "partage"));
	ASSERT_TRUE(ds[2].source == NkAIStoreSource::NK_AIStoreSource_Extra);
	ASSERT_TRUE(Contains(ds[2].path, "reseau"));
	// « partage » est écrit deux fois (variable et dossiers.txt) : une seule entrée.
	int32 shared = 0;
	for (usize i = 0; i < ds.Size(); ++i)
		if (Contains(ds[i].path, "partage"))
			++shared;
	ASSERT_EQUAL(1, shared);
	ASSERT_TRUE(ds[3].source == NkAIStoreSource::NK_AIStoreSource_Portable);
	ASSERT_TRUE(ds[ds.Size() - 1].source == NkAIStoreSource::NK_AIStoreSource_Ollama);
	Finish(r);
}

// ── Le manifeste : aller et retour, chemin à espaces, nom:étiquette ─────────────
TEST_CASE(NKConverseStore, ManifestRoundTrip) {
	NkString n, e;
	NkAILabelName("Ilyana", n, e);
	ASSERT_TRUE(Equals(n, "ilyana") && Equals(e, "latest"));
	NkAILabelName("nemotron-bolt:e4b", n, e);
	ASSERT_TRUE(Equals(n, "nemotron-bolt") && Equals(e, "e4b"));
	NkAIModel m;
	m.name = NkString("ilyana");
	m.format = NkString("adaptateur");
	m.base = NkString("nemotron-bolt:e4b");
	m.capabilities = NkString("discuter, outils");
	m.priority = 100;
	m.context = 8192;
	NkAIModelFile f;
	f.role = NkString("adaptateur");
	f.hash = NkString("ab12");
	f.size = 6180446624LL;
	f.path = NkString("E:/Dossier avec espaces/ilyana.gguf");
	m.files.PushBack(f);
	NkAIModel l;
	NkString err;
	ASSERT_TRUE(NkAIReadManifest(NkAIWriteManifest(m), l, err));
	ASSERT_TRUE(Equals(l.FullName(), "ilyana:latest"));
	ASSERT_TRUE(Equals(l.base, "nemotron-bolt:e4b"));
	ASSERT_EQUAL(100, l.priority);
	ASSERT_EQUAL(8192, l.context);
	ASSERT_EQUAL(1, (int)l.files.Size());
	if (l.files.Size() != 1)
		return;
	ASSERT_TRUE(l.files[0].size == 6180446624LL);
	ASSERT_TRUE(Equals(l.files[0].path, "E:/Dossier avec espaces/ilyana.gguf"));
	ASSERT_TRUE(Equals(l.files[0].hash, "ab12"));
	ASSERT_FALSE(NkAIReadManifest(NkString("nom = ../x\n"), l, err));
}

// ── Déclarer : l'empreinte est calculée, RIEN n'est copié, le modèle est trouvé complet ─────────────
TEST_CASE(NKConverseStore, DeclareWithoutCopy) {
	const NkString r = Prepare("declarer");
	const NkString weights = JoinPath(JoinPath(r, "Rihen Modeles"), "poids essai.gguf");
	Write(weights, "abc");
	ASSERT_TRUE(Declare(JoinPath(r, "u"), "essai:v1", weights, "gguf", 0));
	ASSERT_FALSE(NkDirectory::Exists(JoinPath(JoinPath(r, "u"), "blobs").CStr())); // aucune copie
	ASSERT_TRUE(Equals(NkFile::ReadAllText(weights.CStr()), "abc"));			   // le fichier n'a pas bougé
	NkVector<NkAIModel> ms;
	NkAISearchModels(ms);
	const int32 i = NkAIFindModel(ms, "essai:v1");
	ASSERT_TRUE(i >= 0);
	if (i < 0) { // un échec ne doit pas devenir un plantage qui masque les cas suivants
		Finish(r);
		return;
	}
	const NkAIModel &m = ms[static_cast<usize>(i)];
	ASSERT_TRUE(m.full);
	ASSERT_TRUE(m.source == NkAIStoreSource::NK_AIStoreSource_User);
	ASSERT_TRUE(Equals(m.files[0].hash, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
	ASSERT_TRUE(Equals(m.files[0].resolved, weights.CStr()));
	// Redéclarer range l'ancien manifeste, sans l'écraser.
	ASSERT_TRUE(Declare(JoinPath(r, "u"), "essai:v1", weights, "gguf", 5));
	ASSERT_TRUE(
		NkFile::Exists(JoinPath(JoinPath(JoinPath(JoinPath(r, "u"), "manifestes_anciens"), "essai"), "v1.1").CStr()));
	Finish(r);
}

// ── Les mêmes poids une seule fois : un blob du dossier PARTAGÉ sert un manifeste de l'utilisateur ─────────────
TEST_CASE(NKConverseStore, BlobByHashInShared) {
	const NkString r = Prepare("blob");
	const char *hex = "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
	Write(JoinPath(JoinPath(JoinPath(r, "partage"), "blobs"), (NkString("sha256-") + hex).CStr()), "abc");
	Write(JoinPath(JoinPath(JoinPath(JoinPath(r, "u"), "manifestes"), "partage-seul"), "latest"),
		  (NkString("nom = partage-seul\nformat = gguf\nfichier = poids sha256:") + hex + " 3\n").CStr());
	NkVector<NkAIModel> ms;
	NkAISearchModels(ms);
	const int32 i = NkAIFindModel(ms, "partage-seul");
	ASSERT_TRUE(i >= 0);
	if (i < 0) { // un échec ne doit pas devenir un plantage qui masque les cas suivants
		Finish(r);
		return;
	}
	ASSERT_TRUE(ms[static_cast<usize>(i)].full);
	ASSERT_TRUE(Contains(ms[static_cast<usize>(i)].files[0].resolved, "partage"));
	Finish(r);
}

// ── Taille fausse : incomplet, avec son motif, jamais choisi ─────────────
TEST_CASE(NKConverseStore, WrongSizeIncomplete) {
	const NkString r = Prepare("taille");
	const NkString weights = JoinPath(r, "poids.gguf");
	Write(weights, "abcd");
	Write(JoinPath(JoinPath(JoinPath(JoinPath(r, "u"), "manifestes"), "tronque"), "latest"),
		  (NkString("nom = tronque\npriorite = 50\nfichier = poids sha256:- 999 ") + weights + "\n").CStr());
	NkVector<NkAIModel> ms;
	NkAISearchModels(ms);
	const int32 i = NkAIFindModel(ms, "tronque");
	ASSERT_TRUE(i >= 0);
	if (i < 0) { // un échec ne doit pas devenir un plantage qui masque les cas suivants
		Finish(r);
		return;
	}
	ASSERT_FALSE(ms[static_cast<usize>(i)].full);
	ASSERT_TRUE(Contains(ms[static_cast<usize>(i)].pattern, "taille"));
	ASSERT_TRUE(NkAIDefaultModel(ms).Empty());
	Finish(r);
}

// ── Le premier trouvé gagne : l'utilisateur passe devant le partagé ─────────────
TEST_CASE(NKConverseStore, FirstFoundWins) {
	const NkString r = Prepare("premier");
	const NkString weights = JoinPath(r, "p.gguf");
	Write(weights, "abc");
	Write(JoinPath(JoinPath(JoinPath(JoinPath(r, "u"), "manifestes"), "double"), "latest"),
		  (NkString("nom = double\ndescription = chez-moi\nfichier = poids sha256:- 3 ") + weights + "\n").CStr());
	Write(JoinPath(JoinPath(JoinPath(JoinPath(r, "partage"), "manifestes"), "double"), "latest"),
		  (NkString("nom = double\ndescription = partage\nfichier = poids sha256:- 3 ") + weights + "\n").CStr());
	NkVector<NkAIModel> ms;
	NkAISearchModels(ms);
	const int32 i = NkAIFindModel(ms, "double");
	ASSERT_TRUE(i >= 0);
	if (i < 0) { // un échec ne doit pas devenir un plantage qui masque les cas suivants
		Finish(r);
		return;
	}
	ASSERT_TRUE(Equals(ms[static_cast<usize>(i)].description, "chez-moi"));
	Finish(r);
}

// ── Un modèle qui n'est QUE dans un dossier partagé (dossiers.txt) est trouvé ─────────────
TEST_CASE(NKConverseStore, SharedFolderModel) {
	const NkString r = Prepare("partage");
	env::SetEnvVar("NK_IA_MODELES_PLUS", "");
	Write(JoinPath(JoinPath(r, "u"), "dossiers.txt"), (JoinPath(r, "mac-bureau") + "\n").CStr());
	const NkString weights = JoinPath(JoinPath(r, "mac-bureau"), "w.gguf");
	Write(weights, "abc");
	ASSERT_TRUE(Declare(JoinPath(r, "mac-bureau"), "bureau:latest", weights, "gguf", 0));
	NkVector<NkAIModel> ms;
	NkAISearchModels(ms);
	const int32 i = NkAIFindModel(ms, "bureau");
	ASSERT_TRUE(i >= 0);
	if (i < 0) { // un échec ne doit pas devenir un plantage qui masque les cas suivants
		Finish(r);
		return;
	}
	ASSERT_TRUE(ms[static_cast<usize>(i)].source == NkAIStoreSource::NK_AIStoreSource_Extra);
	ASSERT_TRUE(ms[static_cast<usize>(i)].full);
	Finish(r);
}

// ── Ollama : ses manifestes JSON et ses blobs, lus sans être copiés ─────────────
TEST_CASE(NKConverseStore, OllamaReadAsIs) {
	const NkString r = Prepare("ollama");
	const char *hex = "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
	const NkString o = JoinPath(r, "ollama");
	Write(JoinPath(JoinPath(o, "blobs"), (NkString("sha256-") + hex).CStr()), "abc");
	// clang-format off
	Write(JoinPath(JoinPath(JoinPath(JoinPath(JoinPath(o, "manifests"), "registry.ollama.ai"), "library"), "qwen-faux"), "7b"),
		   (NkString("{\"schemaVersion\":2,\"layers\":[{\"mediaType\":\"application/vnd.ollama.image.model\",\"digest\":\"sha256:") + hex +
			"\",\"size\":3},{\"mediaType\":\"application/vnd.ollama.image.template\",\"digest\":\"sha256:00\",\"size\":9}]}")
			   .CStr());
	// clang-format on
	NkVector<NkAIModel> ms;
	NkAISearchModels(ms);
	const int32 i = NkAIFindModel(ms, "qwen-faux:7b");
	ASSERT_TRUE(i >= 0);
	if (i < 0) { // un échec ne doit pas devenir un plantage qui masque les cas suivants
		Finish(r);
		return;
	}
	const NkAIModel &m = ms[static_cast<usize>(i)];
	ASSERT_TRUE(m.source == NkAIStoreSource::NK_AIStoreSource_Ollama);
	ASSERT_TRUE(Equals(m.engine, "ollama"));
	ASSERT_EQUAL(1, (int)m.files.Size()); // le gabarit n'est pas un fichier de poids
	ASSERT_TRUE(m.full);
	Finish(r);
}

// ── Le défaut : Ilyana quand elle est là (adaptateur + base) ; sinon RIEN, l'application garde le sien ─────────────
TEST_CASE(NKConverseStore, DefaultIlyanaThenNothing) {
	const NkString r = Prepare("defaut");
	const NkString u = JoinPath(r, "u");
	const NkString base = JoinPath(r, "bolt.gguf"), adapt = JoinPath(r, "ilyana.gguf"),
				   other = JoinPath(r, "autre.gguf");
	Write(base, "base");
	Write(adapt, "adaptateur");
	Write(other, "autre");
	NkVector<NkAIModel> ms;
	// Rien dans le magasin : vide, l'application garde son modèle.
	NkAISearchModels(ms);
	NkString why;
	ASSERT_TRUE(NkAIDefaultModel(ms, &why).Empty());
	ASSERT_TRUE(Contains(why, "garde le sien"));
	// Un autre modèle candidat (priorité 10) déclaré AVANT, et Ilyana SANS sa base : l'autre.
	ASSERT_TRUE(Declare(u, "autre", other, "gguf", 10));
	ASSERT_TRUE(Declare(u, "ilyana", adapt, "adaptateur", 100, "nemotron-bolt:e4b"));
	NkAISearchModels(ms);
	ASSERT_FALSE(ms[static_cast<usize>(NkAIFindModel(ms, "ilyana"))].full);
	ASSERT_TRUE(Equals(NkAIDefaultModel(ms), "autre:latest"));
	// Sa base arrive : Ilyana.
	ASSERT_TRUE(Declare(u, "nemotron-bolt:e4b", base, "gguf", 0));
	NkAISearchModels(ms);
	ASSERT_TRUE(Equals(NkAIDefaultModel(ms, &why), "ilyana:latest"));
	// Le choix de l'utilisateur passe devant : reglages.txt, puis NK_IA_MODELE.
	ASSERT_TRUE(NkAIWriteDefault(NkString("autre")));
	ASSERT_TRUE(Equals(NkAIDefaultModel(ms, &why), "autre:latest"));
	ASSERT_TRUE(Contains(why, "reglages.txt"));
	ASSERT_TRUE(NkAIWriteDefault(NkString("ilyana")));
	ASSERT_TRUE(Equals(NkAIDefaultSetting(), "ilyana"));
	env::SetEnvVar("NK_IA_MODELE", "autre:latest");
	ASSERT_TRUE(Equals(NkAIDefaultModel(ms), "autre:latest"));
	// (25/12/2026) Un choix vers un modèle absent n'est plus remplacé en silence : il est RENDU, et
	// `pourquoi` le refuse en le nommant (le banc complet : tests/test_demande_absente.cpp). Avant (19/12), on
	// retombait sur le suivant, ce que ces deux lignes vérifiaient :
	//   ASSERT_TRUE(Egal(NkIaModeleParDefaut(ms, &pourquoi), "ilyana:latest"));
	//   ASSERT_TRUE(Contient(pourquoi, "introuvable"));
	env::SetEnvVar("NK_IA_MODELE", "inconnu");
	ASSERT_TRUE(Equals(NkAIDefaultModel(ms, &why), "inconnu"));
	ASSERT_TRUE(Contains(why, "REFUS"));
	ASSERT_TRUE(Contains(why, "introuvable"));
	env::SetEnvVar("NK_IA_MODELE", "");
	Finish(r);
}

// ── Toutes nos applications : NkAIReadSettings pose le défaut du magasin, sans rien casser ─────────────
namespace {
	const NkProviderSettings *Provider(const NkVector<NkProviderSettings> &fs, const char *id) {
		for (usize i = 0; i < fs.Size(); ++i)
			if (Equals(fs[i].id, id))
				return &fs[i];
		return nullptr;
	}
} // namespace

TEST_CASE(NKConverseStore, ApplicationSettings) {
	const NkString r = Prepare("reglages");
	env::SetEnvVar("NK_IA_SERVICE", "");
	const NkString folder = JoinPath(r, "reglages"), u = JoinPath(r, "u");
	NkVector<NkProviderSettings> fs;
	NkString active;
	// 1. Magasin vide : les fournisseurs d'avant, inchangés.
	NkAIReadSettings(folder, fs, active);
	ASSERT_EQUAL(4, (int)fs.Size());
	ASSERT_TRUE(active.Empty());
	ASSERT_TRUE(Provider(fs, "ollama-local") && Provider(fs, "ollama-local")->model.Empty());
	// 2. Un défaut servi par Ollama : il devient le modèle d'Ollama local, qui n'en avait pas.
	const char *hex = "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
	const NkString o = JoinPath(r, "ollama");
	Write(JoinPath(JoinPath(o, "blobs"), (NkString("sha256-") + hex).CStr()), "abc");
	Write(JoinPath(JoinPath(JoinPath(JoinPath(JoinPath(o, "manifests"), "registry.ollama.ai"), "library"), "qwen-faux"),
				   "7b"),
		  (NkString("{\"layers\":[{\"mediaType\":\"application/vnd.ollama.image.model\",\"digest\":\"sha256:") + hex +
		   "\",\"size\":3}]}")
			  .CStr());
	ASSERT_TRUE(NkAIWriteDefault(NkString("qwen-faux:7b")));
	NkAIReadSettings(folder, fs, active);
	ASSERT_TRUE(Equals(Provider(fs, "ollama-local")->model, "qwen-faux:7b"));
	ASSERT_TRUE(Provider(fs, "nos-modeles") == nullptr);
	// 3. Ilyana (notre moteur) est le défaut, service ARRÊTÉ : listée, pas active ; Ollama garde son choix vide.
	const NkString base = JoinPath(r, "bolt.gguf"), adapt = JoinPath(r, "ilyana.gguf");
	Write(base, "base");
	Write(adapt, "adaptateur");
	ASSERT_TRUE(Declare(u, "nemotron-bolt:e4b", base, "gguf", 0));
	ASSERT_TRUE(Declare(u, "ilyana", adapt, "adaptateur", 100, "nemotron-bolt:e4b"));
	ASSERT_TRUE(NkAIWriteDefault(NkString("ilyana")));
	NkAIReadSettings(folder, fs, active);
	ASSERT_TRUE(Provider(fs, "nos-modeles") != nullptr);
	ASSERT_TRUE(Provider(fs, "nos-modeles") && Equals(Provider(fs, "nos-modeles")->model, "ilyana:latest"));
	ASSERT_TRUE(active.Empty());
	ASSERT_TRUE(Provider(fs, "ollama-local")->model.Empty());
	// 4. Le service tourne (service.txt, écrit par le service) : Ilyana devient l'actif.
	Write(JoinPath(u, "service.txt"), "adresse = http://127.0.0.1:11488\n");
	NkAIReadSettings(folder, fs, active);
	ASSERT_TRUE(Equals(active, "nos-modeles"));
	// 5. Un choix DISTANT de l'utilisateur (Claude) n'est jamais remplacé.
	NkVector<NkProviderSettings> defaults;
	NkAIDefaultProviders(defaults);
	ASSERT_TRUE(NkAIWriteSettings(folder, defaults, NkString("claude-api")));
	NkAIReadSettings(folder, fs, active);
	ASSERT_TRUE(Equals(active, "claude-api"));
	// 6. Un choix local, et le service qui s'arrête : l'actif « nos-modeles » enregistré revient à Ollama local.
	NkAIDefaultProviders(defaults);
	ASSERT_TRUE(NkAIWriteSettings(folder, defaults, NkString("nos-modeles")));
	NkFile::Delete(JoinPath(u, "service.txt").CStr());
	NkAIReadSettings(folder, fs, active);
	ASSERT_TRUE(Equals(active, "ollama-local"));
	// 7. Une adresse de service hors de cette machine est ignorée.
	env::SetEnvVar("NK_IA_SERVICE", "http://10.0.0.2:11488");
	ASSERT_TRUE(NkAIServiceAddress().Empty());
	env::SetEnvVar("NK_IA_SERVICE", "");
	Finish(r);
}
