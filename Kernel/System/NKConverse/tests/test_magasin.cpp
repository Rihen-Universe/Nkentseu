// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// Banc du magasin de modèles (19/12/2026, ilyana-partout-1) : NkConverseEmpreinte.h et NkConverseMagasin.h.
// Tout se passe dans un dossier temporaire (nkconverse_magasin_test_*) : NK_IA_MODELES, NK_IA_MODELES_PLUS et
// OLLAMA_MODELS y sont posés ; rien n'est lu ni écrit chez l'utilisateur, aucun réseau, aucune carte graphique.
// Les « poids » sont de petits fichiers de texte.
//
// CONTRE-ÉPREUVES : relancer la suite avec NK_IA_MAGASIN_MUTATION = sha-faux, sans-blobs, taille-ignoree,
// priorite-ignoree, dernier-gagne ou sans-plus ; chaque valeur doit faire rougir au moins un cas.
// -----------------------------------------------------------------------------
#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKConverse/NkConverseMagasin.h"
#include "NKConverse/NkConverseFournisseurs.h" // NkIaLireReglages et NkIaAppliquerMagasin

#include <cstring>

using namespace nkentseu;
using namespace nkentseu::converse;

namespace {
	bool Egal(const NkString &s, const char *attendu) {
		return strcmp(s.CStr(), attendu) == 0;
	}
	bool Contient(const NkString &s, const char *morceau) {
		return strstr(s.CStr(), morceau) != nullptr;
	}
	NkString J(const NkString &a, const char *b) {
		return (NkPath(a.CStr()) / b).ToString();
	}
	/// Un dossier temporaire neuf, et l'environnement du magasin posé dedans.
	NkString Preparer(const char *cas) {
		const NkString r = J(NkDirectory::GetTempDirectory().ToString(), (NkString("nkconverse_magasin_test_") + cas).CStr());
		if (NkDirectory::Exists(r.CStr()))
			NkDirectory::Delete(r.CStr(), true);
		NkDirectory::CreateRecursive(r.CStr());
		NkDirectory::CreateRecursive(J(r, "u").CStr());
		env::SetEnvVar("NK_IA_MODELES", J(r, "u").CStr());
		env::SetEnvVar("NK_IA_MODELES_PLUS", J(r, "partage").CStr());
		env::SetEnvVar("OLLAMA_MODELS", J(r, "ollama").CStr());
		env::SetEnvVar("NK_IA_MODELE", "");
		return r;
	}
	void Finir(const NkString &r) {
		env::SetEnvVar("NK_IA_MODELES", "");
		env::SetEnvVar("NK_IA_MODELES_PLUS", "");
		env::SetEnvVar("OLLAMA_MODELS", "");
		env::SetEnvVar("NK_IA_MODELE", "");
		NkDirectory::Delete(r.CStr(), true);
	}
	void Ecrire(const NkString &chemin, const char *texte) {
		const NkString d = NkPath(chemin.CStr()).GetParent().ToString();
		NkDirectory::CreateRecursive(d.CStr());
		NkFile::WriteAllText(chemin.CStr(), texte);
	}
	/// Un modèle à un fichier de poids externe ; déclaré dans `magasin`.
	bool Declarer(const NkString &magasin, const char *nom, const NkString &poids, const char *format, int32 priorite,
				  const char *base = "") {
		NkIaModele m;
		NkIaNomEtiquette(nom, m.nom, m.etiquette);
		m.format = NkString(format);
		m.priorite = priorite;
		m.base = NkString(base);
		NkIaFichierModele f;
		f.role = NkString(Egal(m.format, "adaptateur") ? "adaptateur" : "poids");
		f.chemin = poids;
		m.fichiers.PushBack(f);
		NkString err;
		return NkIaDeclarerModele(m, magasin, err);
	}
} // namespace

// ── L'empreinte : les vecteurs du NIST (FIPS 180-4), et un fichier lu par morceaux ─────────────
TEST_CASE(NKConverseMagasin, Sha256Vecteurs) {
	ASSERT_TRUE(Egal(NkSha256Texte("", 0), "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"));
	ASSERT_TRUE(Egal(NkSha256Texte("abc", 3), "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
	const char *m448 = "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
	ASSERT_TRUE(Egal(NkSha256Texte(m448, strlen(m448)), "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1"));
	// Un million de « a », donné par morceaux de 1000 : le flux et le remplissage partiel des blocs.
	char mille[1000];
	for (int32 i = 0; i < 1000; ++i)
		mille[i] = 'a';
	NkSha256Flux s;
	s.Commencer();
	for (int32 i = 0; i < 1000; ++i)
		s.Ajouter(mille, 1000);
	uint8 d[32];
	s.Finir(d);
	ASSERT_TRUE(Egal(NkSha256Hex(d), "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0"));
}

TEST_CASE(NKConverseMagasin, Sha256Fichier) {
	const NkString r = Preparer("sha");
	const NkString f = J(r, "abc.bin");
	Ecrire(f, "abc");
	NkString hex;
	int64 n = 0;
	ASSERT_TRUE(NkSha256Fichier(f.CStr(), hex, n));
	ASSERT_EQUAL(3, (int)n);
	ASSERT_TRUE(Egal(hex, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
	ASSERT_FALSE(NkSha256Fichier(J(r, "absent.bin").CStr(), hex, n));
	Finir(r);
}

// ── Les dossiers : l'ordre, le partagé (variable ET dossiers.txt), sans doublon ─────────────
TEST_CASE(NKConverseMagasin, DossiersOrdreEtPartage) {
	const NkString r = Preparer("dossiers");
	Ecrire(J(J(r, "u"), "dossiers.txt"), (NkString("# un partage reseau\n") + J(r, "reseau") + "\n" + J(r, "partage") + "\n").CStr());
	NkVector<NkIaDossierMagasin> ds;
	NkIaMagasinDossiers(ds);
	ASSERT_TRUE(ds.Size() >= 5);
	if (ds.Size() < 5) {
		Finir(r);
		return;
	}
	ASSERT_TRUE(ds[0].source == NkIaSourceMagasin::NK_UTILISATEUR);
	ASSERT_TRUE(Contient(ds[0].chemin, "nkconverse_magasin_test_dossiers"));
	ASSERT_TRUE(ds[1].source == NkIaSourceMagasin::NK_PLUS);
	ASSERT_TRUE(Contient(ds[1].chemin, "partage"));
	ASSERT_TRUE(ds[2].source == NkIaSourceMagasin::NK_PLUS);
	ASSERT_TRUE(Contient(ds[2].chemin, "reseau"));
	// « partage » est écrit deux fois (variable et dossiers.txt) : une seule entrée.
	int32 partages = 0;
	for (usize i = 0; i < ds.Size(); ++i)
		if (Contient(ds[i].chemin, "partage"))
			++partages;
	ASSERT_EQUAL(1, partages);
	ASSERT_TRUE(ds[3].source == NkIaSourceMagasin::NK_PORTABLE);
	ASSERT_TRUE(ds[ds.Size() - 1].source == NkIaSourceMagasin::NK_OLLAMA);
	Finir(r);
}

// ── Le manifeste : aller et retour, chemin à espaces, nom:étiquette ─────────────
TEST_CASE(NKConverseMagasin, ManifesteAllerRetour) {
	NkString n, e;
	NkIaNomEtiquette("Ilyana", n, e);
	ASSERT_TRUE(Egal(n, "ilyana") && Egal(e, "latest"));
	NkIaNomEtiquette("nemotron-bolt:e4b", n, e);
	ASSERT_TRUE(Egal(n, "nemotron-bolt") && Egal(e, "e4b"));
	NkIaModele m;
	m.nom = NkString("ilyana");
	m.format = NkString("adaptateur");
	m.base = NkString("nemotron-bolt:e4b");
	m.capacites = NkString("discuter, outils");
	m.priorite = 100;
	m.contexte = 8192;
	NkIaFichierModele f;
	f.role = NkString("adaptateur");
	f.empreinte = NkString("ab12");
	f.taille = 6180446624LL;
	f.chemin = NkString("E:/Dossier avec espaces/ilyana.gguf");
	m.fichiers.PushBack(f);
	NkIaModele l;
	NkString err;
	ASSERT_TRUE(NkIaLireManifeste(NkIaEcrireManifeste(m), l, err));
	ASSERT_TRUE(Egal(l.NomComplet(), "ilyana:latest"));
	ASSERT_TRUE(Egal(l.base, "nemotron-bolt:e4b"));
	ASSERT_EQUAL(100, l.priorite);
	ASSERT_EQUAL(8192, l.contexte);
	ASSERT_EQUAL(1, (int)l.fichiers.Size());
	if (l.fichiers.Size() != 1)
		return;
	ASSERT_TRUE(l.fichiers[0].taille == 6180446624LL);
	ASSERT_TRUE(Egal(l.fichiers[0].chemin, "E:/Dossier avec espaces/ilyana.gguf"));
	ASSERT_TRUE(Egal(l.fichiers[0].empreinte, "ab12"));
	ASSERT_FALSE(NkIaLireManifeste(NkString("nom = ../x\n"), l, err));
}

// ── Déclarer : l'empreinte est calculée, RIEN n'est copié, le modèle est trouvé complet ─────────────
TEST_CASE(NKConverseMagasin, DeclarerSansCopier) {
	const NkString r = Preparer("declarer");
	const NkString poids = J(J(r, "Rihen Modeles"), "poids essai.gguf");
	Ecrire(poids, "abc");
	ASSERT_TRUE(Declarer(J(r, "u"), "essai:v1", poids, "gguf", 0));
	ASSERT_FALSE(NkDirectory::Exists(J(J(r, "u"), "blobs").CStr())); // aucune copie
	ASSERT_TRUE(Egal(NkFile::ReadAllText(poids.CStr()), "abc"));		  // le fichier n'a pas bougé
	NkVector<NkIaModele> ms;
	NkIaChercherModeles(ms);
	const int32 i = NkIaTrouverModele(ms, "essai:v1");
	ASSERT_TRUE(i >= 0);
	if (i < 0) { // un échec ne doit pas devenir un plantage qui masque les cas suivants
		Finir(r);
		return;
	}
	const NkIaModele &m = ms[static_cast<usize>(i)];
	ASSERT_TRUE(m.complet);
	ASSERT_TRUE(m.source == NkIaSourceMagasin::NK_UTILISATEUR);
	ASSERT_TRUE(Egal(m.fichiers[0].empreinte, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
	ASSERT_TRUE(Egal(m.fichiers[0].resolu, poids.CStr()));
	// Redéclarer range l'ancien manifeste, sans l'écraser.
	ASSERT_TRUE(Declarer(J(r, "u"), "essai:v1", poids, "gguf", 5));
	ASSERT_TRUE(NkFile::Exists(J(J(J(J(r, "u"), "manifestes_anciens"), "essai"), "v1.1").CStr()));
	Finir(r);
}

// ── Les mêmes poids une seule fois : un blob du dossier PARTAGÉ sert un manifeste de l'utilisateur ─────────────
TEST_CASE(NKConverseMagasin, BlobParEmpreinteDansLePartage) {
	const NkString r = Preparer("blob");
	const char *hex = "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
	Ecrire(J(J(J(r, "partage"), "blobs"), (NkString("sha256-") + hex).CStr()), "abc");
	Ecrire(J(J(J(J(r, "u"), "manifestes"), "partage-seul"), "latest"),
		   (NkString("nom = partage-seul\nformat = gguf\nfichier = poids sha256:") + hex + " 3\n").CStr());
	NkVector<NkIaModele> ms;
	NkIaChercherModeles(ms);
	const int32 i = NkIaTrouverModele(ms, "partage-seul");
	ASSERT_TRUE(i >= 0);
	if (i < 0) { // un échec ne doit pas devenir un plantage qui masque les cas suivants
		Finir(r);
		return;
	}
	ASSERT_TRUE(ms[static_cast<usize>(i)].complet);
	ASSERT_TRUE(Contient(ms[static_cast<usize>(i)].fichiers[0].resolu, "partage"));
	Finir(r);
}

// ── Taille fausse : incomplet, avec son motif, jamais choisi ─────────────
TEST_CASE(NKConverseMagasin, TailleFausseIncomplet) {
	const NkString r = Preparer("taille");
	const NkString poids = J(r, "poids.gguf");
	Ecrire(poids, "abcd");
	Ecrire(J(J(J(J(r, "u"), "manifestes"), "tronque"), "latest"),
		   (NkString("nom = tronque\npriorite = 50\nfichier = poids sha256:- 999 ") + poids + "\n").CStr());
	NkVector<NkIaModele> ms;
	NkIaChercherModeles(ms);
	const int32 i = NkIaTrouverModele(ms, "tronque");
	ASSERT_TRUE(i >= 0);
	if (i < 0) { // un échec ne doit pas devenir un plantage qui masque les cas suivants
		Finir(r);
		return;
	}
	ASSERT_FALSE(ms[static_cast<usize>(i)].complet);
	ASSERT_TRUE(Contient(ms[static_cast<usize>(i)].motif, "taille"));
	ASSERT_TRUE(NkIaModeleParDefaut(ms).Empty());
	Finir(r);
}

// ── Le premier trouvé gagne : l'utilisateur passe devant le partagé ─────────────
TEST_CASE(NKConverseMagasin, PremierTrouveGagne) {
	const NkString r = Preparer("premier");
	const NkString poids = J(r, "p.gguf");
	Ecrire(poids, "abc");
	Ecrire(J(J(J(J(r, "u"), "manifestes"), "double"), "latest"),
		   (NkString("nom = double\ndescription = chez-moi\nfichier = poids sha256:- 3 ") + poids + "\n").CStr());
	Ecrire(J(J(J(J(r, "partage"), "manifestes"), "double"), "latest"),
		   (NkString("nom = double\ndescription = partage\nfichier = poids sha256:- 3 ") + poids + "\n").CStr());
	NkVector<NkIaModele> ms;
	NkIaChercherModeles(ms);
	const int32 i = NkIaTrouverModele(ms, "double");
	ASSERT_TRUE(i >= 0);
	if (i < 0) { // un échec ne doit pas devenir un plantage qui masque les cas suivants
		Finir(r);
		return;
	}
	ASSERT_TRUE(Egal(ms[static_cast<usize>(i)].description, "chez-moi"));
	Finir(r);
}

// ── Un modèle qui n'est QUE dans un dossier partagé (dossiers.txt) est trouvé ─────────────
TEST_CASE(NKConverseMagasin, ModeleDuDossierPartage) {
	const NkString r = Preparer("partage");
	env::SetEnvVar("NK_IA_MODELES_PLUS", "");
	Ecrire(J(J(r, "u"), "dossiers.txt"), (J(r, "mac-bureau") + "\n").CStr());
	const NkString poids = J(J(r, "mac-bureau"), "w.gguf");
	Ecrire(poids, "abc");
	ASSERT_TRUE(Declarer(J(r, "mac-bureau"), "bureau:latest", poids, "gguf", 0));
	NkVector<NkIaModele> ms;
	NkIaChercherModeles(ms);
	const int32 i = NkIaTrouverModele(ms, "bureau");
	ASSERT_TRUE(i >= 0);
	if (i < 0) { // un échec ne doit pas devenir un plantage qui masque les cas suivants
		Finir(r);
		return;
	}
	ASSERT_TRUE(ms[static_cast<usize>(i)].source == NkIaSourceMagasin::NK_PLUS);
	ASSERT_TRUE(ms[static_cast<usize>(i)].complet);
	Finir(r);
}

// ── Ollama : ses manifestes JSON et ses blobs, lus sans être copiés ─────────────
TEST_CASE(NKConverseMagasin, OllamaLuTelQuel) {
	const NkString r = Preparer("ollama");
	const char *hex = "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
	const NkString o = J(r, "ollama");
	Ecrire(J(J(o, "blobs"), (NkString("sha256-") + hex).CStr()), "abc");
	Ecrire(J(J(J(J(J(o, "manifests"), "registry.ollama.ai"), "library"), "qwen-faux"), "7b"),
		   (NkString("{\"schemaVersion\":2,\"layers\":[{\"mediaType\":\"application/vnd.ollama.image.model\",\"digest\":\"sha256:") + hex +
			"\",\"size\":3},{\"mediaType\":\"application/vnd.ollama.image.template\",\"digest\":\"sha256:00\",\"size\":9}]}")
			   .CStr());
	NkVector<NkIaModele> ms;
	NkIaChercherModeles(ms);
	const int32 i = NkIaTrouverModele(ms, "qwen-faux:7b");
	ASSERT_TRUE(i >= 0);
	if (i < 0) { // un échec ne doit pas devenir un plantage qui masque les cas suivants
		Finir(r);
		return;
	}
	const NkIaModele &m = ms[static_cast<usize>(i)];
	ASSERT_TRUE(m.source == NkIaSourceMagasin::NK_OLLAMA);
	ASSERT_TRUE(Egal(m.moteur, "ollama"));
	ASSERT_EQUAL(1, (int)m.fichiers.Size()); // le gabarit n'est pas un fichier de poids
	ASSERT_TRUE(m.complet);
	Finir(r);
}

// ── Le défaut : Ilyana quand elle est là (adaptateur + base) ; sinon RIEN, l'application garde le sien ─────────────
TEST_CASE(NKConverseMagasin, DefautIlyanaPuisRien) {
	const NkString r = Preparer("defaut");
	const NkString u = J(r, "u");
	const NkString base = J(r, "bolt.gguf"), adapt = J(r, "ilyana.gguf"), autre = J(r, "autre.gguf");
	Ecrire(base, "base");
	Ecrire(adapt, "adaptateur");
	Ecrire(autre, "autre");
	NkVector<NkIaModele> ms;
	// Rien dans le magasin : vide, l'application garde son modèle.
	NkIaChercherModeles(ms);
	NkString pourquoi;
	ASSERT_TRUE(NkIaModeleParDefaut(ms, &pourquoi).Empty());
	ASSERT_TRUE(Contient(pourquoi, "garde le sien"));
	// Un autre modèle candidat (priorité 10) déclaré AVANT, et Ilyana SANS sa base : l'autre.
	ASSERT_TRUE(Declarer(u, "autre", autre, "gguf", 10));
	ASSERT_TRUE(Declarer(u, "ilyana", adapt, "adaptateur", 100, "nemotron-bolt:e4b"));
	NkIaChercherModeles(ms);
	ASSERT_FALSE(ms[static_cast<usize>(NkIaTrouverModele(ms, "ilyana"))].complet);
	ASSERT_TRUE(Egal(NkIaModeleParDefaut(ms), "autre:latest"));
	// Sa base arrive : Ilyana.
	ASSERT_TRUE(Declarer(u, "nemotron-bolt:e4b", base, "gguf", 0));
	NkIaChercherModeles(ms);
	ASSERT_TRUE(Egal(NkIaModeleParDefaut(ms, &pourquoi), "ilyana:latest"));
	// Le choix de l'utilisateur passe devant : reglages.txt, puis NK_IA_MODELE.
	ASSERT_TRUE(NkIaEcrireDefaut(NkString("autre")));
	ASSERT_TRUE(Egal(NkIaModeleParDefaut(ms, &pourquoi), "autre:latest"));
	ASSERT_TRUE(Contient(pourquoi, "reglages.txt"));
	ASSERT_TRUE(NkIaEcrireDefaut(NkString("ilyana")));
	ASSERT_TRUE(Egal(NkIaDefautReglage(), "ilyana"));
	env::SetEnvVar("NK_IA_MODELE", "autre:latest");
	ASSERT_TRUE(Egal(NkIaModeleParDefaut(ms), "autre:latest"));
	// (25/12/2026, ilyana-outils-1) Un choix vers un modèle absent n'est plus remplacé en silence : il est RENDU, et
	// `pourquoi` le refuse en le nommant (le banc complet : tests/test_demande_absente.cpp). Avant (19/12), on
	// retombait sur le suivant, ce que ces deux lignes vérifiaient :
	//   ASSERT_TRUE(Egal(NkIaModeleParDefaut(ms, &pourquoi), "ilyana:latest"));
	//   ASSERT_TRUE(Contient(pourquoi, "introuvable"));
	env::SetEnvVar("NK_IA_MODELE", "inconnu");
	ASSERT_TRUE(Egal(NkIaModeleParDefaut(ms, &pourquoi), "inconnu"));
	ASSERT_TRUE(Contient(pourquoi, "REFUS"));
	ASSERT_TRUE(Contient(pourquoi, "introuvable"));
	env::SetEnvVar("NK_IA_MODELE", "");
	Finir(r);
}

// ── Toutes nos applications : NkIaLireReglages pose le défaut du magasin, sans rien casser ─────────────
namespace {
	const NkReglagesFournisseur *Fournisseur(const NkVector<NkReglagesFournisseur> &fs, const char *id) {
		for (usize i = 0; i < fs.Size(); ++i)
			if (Egal(fs[i].id, id))
				return &fs[i];
		return nullptr;
	}
} // namespace

TEST_CASE(NKConverseMagasin, ReglagesDesApplications) {
	const NkString r = Preparer("reglages");
	env::SetEnvVar("NK_IA_SERVICE", "");
	const NkString dossier = J(r, "reglages"), u = J(r, "u");
	NkVector<NkReglagesFournisseur> fs;
	NkString actif;
	// 1. Magasin vide : les fournisseurs d'avant, inchangés.
	NkIaLireReglages(dossier, fs, actif);
	ASSERT_EQUAL(4, (int)fs.Size());
	ASSERT_TRUE(actif.Empty());
	ASSERT_TRUE(Fournisseur(fs, "ollama-local") && Fournisseur(fs, "ollama-local")->modele.Empty());
	// 2. Un défaut servi par Ollama : il devient le modèle d'Ollama local, qui n'en avait pas.
	const char *hex = "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
	const NkString o = J(r, "ollama");
	Ecrire(J(J(o, "blobs"), (NkString("sha256-") + hex).CStr()), "abc");
	Ecrire(J(J(J(J(J(o, "manifests"), "registry.ollama.ai"), "library"), "qwen-faux"), "7b"),
		   (NkString("{\"layers\":[{\"mediaType\":\"application/vnd.ollama.image.model\",\"digest\":\"sha256:") + hex + "\",\"size\":3}]}").CStr());
	ASSERT_TRUE(NkIaEcrireDefaut(NkString("qwen-faux:7b")));
	NkIaLireReglages(dossier, fs, actif);
	ASSERT_TRUE(Egal(Fournisseur(fs, "ollama-local")->modele, "qwen-faux:7b"));
	ASSERT_TRUE(Fournisseur(fs, "nos-modeles") == nullptr);
	// 3. Ilyana (notre moteur) est le défaut, service ARRÊTÉ : listée, pas active ; Ollama garde son choix vide.
	const NkString base = J(r, "bolt.gguf"), adapt = J(r, "ilyana.gguf");
	Ecrire(base, "base");
	Ecrire(adapt, "adaptateur");
	ASSERT_TRUE(Declarer(u, "nemotron-bolt:e4b", base, "gguf", 0));
	ASSERT_TRUE(Declarer(u, "ilyana", adapt, "adaptateur", 100, "nemotron-bolt:e4b"));
	ASSERT_TRUE(NkIaEcrireDefaut(NkString("ilyana")));
	NkIaLireReglages(dossier, fs, actif);
	ASSERT_TRUE(Fournisseur(fs, "nos-modeles") != nullptr);
	ASSERT_TRUE(Fournisseur(fs, "nos-modeles") && Egal(Fournisseur(fs, "nos-modeles")->modele, "ilyana:latest"));
	ASSERT_TRUE(actif.Empty());
	ASSERT_TRUE(Fournisseur(fs, "ollama-local")->modele.Empty());
	// 4. Le service tourne (service.txt, écrit par le service) : Ilyana devient l'actif.
	Ecrire(J(u, "service.txt"), "adresse = http://127.0.0.1:11488\n");
	NkIaLireReglages(dossier, fs, actif);
	ASSERT_TRUE(Egal(actif, "nos-modeles"));
	// 5. Un choix DISTANT de l'utilisateur (Claude) n'est jamais remplacé.
	NkVector<NkReglagesFournisseur> defauts;
	NkIaFournisseursParDefaut(defauts);
	ASSERT_TRUE(NkIaEcrireReglages(dossier, defauts, NkString("claude-api")));
	NkIaLireReglages(dossier, fs, actif);
	ASSERT_TRUE(Egal(actif, "claude-api"));
	// 6. Un choix local, et le service qui s'arrête : l'actif « nos-modeles » enregistré revient à Ollama local.
	NkIaFournisseursParDefaut(defauts);
	ASSERT_TRUE(NkIaEcrireReglages(dossier, defauts, NkString("nos-modeles")));
	NkFile::Delete(J(u, "service.txt").CStr());
	NkIaLireReglages(dossier, fs, actif);
	ASSERT_TRUE(Egal(actif, "ollama-local"));
	// 7. Une adresse de service hors de cette machine est ignorée.
	env::SetEnvVar("NK_IA_SERVICE", "http://10.0.0.2:11488");
	ASSERT_TRUE(NkIaServiceAdresse().Empty());
	env::SetEnvVar("NK_IA_SERVICE", "");
	Finir(r);
}
