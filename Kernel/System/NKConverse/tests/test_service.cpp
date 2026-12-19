// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// Banc du service de nos modèles (19/12/2026, ilyana-partout-2) : NkConverseService.h, et le repli des applications
// (NkIaAppliquerMagasin, NkIaServiceAdresse).
// Tout se passe dans un dossier temporaire (nkconverse_service_test_*) : NK_IA_MODELES, NK_IA_MODELES_PLUS et
// OLLAMA_MODELS y sont posés ; rien n'est lu ni écrit chez l'utilisateur. Réseau : 127.0.0.1 seulement. AUCUN modèle
// chargé, aucune carte graphique : le moteur d'essai répond une phrase fixe, Ollama est le faux serveur des bancs.
// Le client est CELUI DE PRODUCTION (NkIaDiscuter, NkIaListerModeles) : ce qui passe ici passe dans nos applications.
//
// CONTRE-ÉPREUVES : relancer la suite avec NK_IA_MAGASIN_MUTATION = service-garde-fichier, flux-entier, pid-ignore ou
// sans-repli ; chaque valeur doit faire rougir au moins un cas.
// -----------------------------------------------------------------------------
#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKConverse/NkConverseService.h"
#include "NKConverse/NkConverseFauxServeur.h"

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
	NkString Preparer(const char *cas) {
		const NkString r = J(NkDirectory::GetTempDirectory().ToString(), (NkString("nkconverse_service_test_") + cas).CStr());
		if (NkDirectory::Exists(r.CStr()))
			NkDirectory::Delete(r.CStr(), true);
		NkDirectory::CreateRecursive(J(r, "u").CStr());
		env::SetEnvVar("NK_IA_MODELES", J(r, "u").CStr());
		env::SetEnvVar("NK_IA_MODELES_PLUS", J(r, "partage").CStr());
		env::SetEnvVar("OLLAMA_MODELS", J(r, "ollama").CStr());
		env::SetEnvVar("NK_IA_MODELE", "");
		env::SetEnvVar("NK_IA_SERVICE", "");
		env::SetEnvVar("NK_IA_COMMANDE", "");
		return r;
	}
	void Finir(const NkString &r) {
		env::SetEnvVar("NK_IA_MODELES", "");
		env::SetEnvVar("NK_IA_MODELES_PLUS", "");
		env::SetEnvVar("OLLAMA_MODELS", "");
		env::SetEnvVar("NK_IA_COMMANDE", "");
		env::SetEnvVar("NK_IA_OLLAMA", "");
		env::SetEnvVar("NK_IA_MOTEUR_NKINFER", "");
		NkDirectory::Delete(r.CStr(), true);
	}
	void Ecrire(const NkString &chemin, const char *texte) {
		NkDirectory::CreateRecursive(NkPath(chemin.CStr()).GetParent().ToString().CStr());
		NkFile::WriteAllText(chemin.CStr(), texte);
	}
	/// Un modèle de NOTRE moteur (nkinfer), de petits « poids » de texte, déclaré dans le magasin de l'utilisateur.
	bool Declarer(const NkString &r, const char *nom, int32 priorite, const char *format = "gguf", const char *base = "") {
		const NkString poids = J(r, (NkString(nom) + ".gguf").CStr());
		Ecrire(poids, nom);
		NkIaModele m;
		NkIaNomEtiquette(nom, m.nom, m.etiquette);
		m.format = NkString(format);
		m.moteur = NkString("nkinfer");
		m.architecture = NkString("gemma4");
		m.priorite = priorite;
		m.base = NkString(base);
		NkIaFichierModele f;
		f.role = NkString(Egal(m.format, "adaptateur") ? "adaptateur" : "poids");
		f.chemin = poids;
		m.fichiers.PushBack(f);
		NkString err;
		return NkIaDeclarerModele(m, J(r, "u"), err);
	}
	NkReglagesFournisseur VersService(const NkString &adresse, const char *modele) {
		NkReglagesFournisseur f;
		f.id = NkString("nos-modeles");
		f.genre = NkGenreFournisseur::NK_OLLAMA;
		f.adresse = adresse;
		f.modele = NkString(modele);
		return f;
	}
	NkRequeteIA Question(const char *texte) {
		NkRequeteIA q;
		NkMessageIA m;
		m.role = NkRoleIA::NK_UTILISATEUR;
		m.texte = NkString(texte);
		q.messages.PushBack(m);
		q.outilsNatifs = false;
		return q;
	}
	const NkReglagesFournisseur *Fournisseur(const NkVector<NkReglagesFournisseur> &fs, const char *id) {
		for (usize i = 0; i < fs.Size(); ++i)
			if (Egal(fs[i].id, id))
				return &fs[i];
		return nullptr;
	}
	/// Une requête HTTP brute (le transport de production), pour les chemins que NkIaDiscuter n'emprunte pas.
	NkResultatHttpIA Http(const NkString &url, const char *corps) {
		NkRequeteHttpIA rq;
		rq.post = corps != nullptr;
		rq.url = url;
		if (corps)
			rq.corps = NkString(corps);
		rq.delaiMs = 10000u;
		NkResultatHttpIA res;
		NkHttpIA(rq, res);
		return res;
	}
} // namespace

// ── 1. Le protocole d'Ollama, par le client de production ; service.txt écrit puis effacé ──────────────
TEST_CASE(NKConverseService, ProtocoleOllamaEtFichier) {
	const NkString r = Preparer("protocole");
	ASSERT_TRUE(Declarer(r, "petit:essai", 100));
	NkIaMoteurEssai essai;
	NkIaService svc;
	svc.moteurs.PushBack(&essai);
	NkString err;
	ASSERT_TRUE(svc.Demarrer(0u, err));
	// service.txt : l'adresse et NOTRE pid ; les applications le trouvent.
	NkString a;
	uint32 pid = 0u;
	ASSERT_TRUE(NkIaLireFichierService(a, pid));
	ASSERT_TRUE(a == svc.Adresse());
	ASSERT_EQUAL((int)NkIaPidCourant(), (int)pid);
	ASSERT_TRUE(NkIaServiceAdresse() == svc.Adresse());
	// La liste, comme celle d'Ollama.
	NkVector<NkConverseModeleInfo> liste;
	NkString motif;
	ASSERT_TRUE(NkIaListerModeles(VersService(svc.Adresse(), "petit:essai"), NkString(), liste, motif) == NkDiagIA::NK_OK);
	bool vu = false;
	for (usize i = 0; i < liste.Size(); ++i)
		vu = vu || Egal(liste[i].nom, "petit:essai");
	ASSERT_TRUE(vu);
	// La conversation, en flux : la phrase fixe, en plusieurs morceaux.
	NkReponseIA rep;
	uint32 morceaux = 0u;
	ASSERT_TRUE(NkIaDiscuter(VersService(svc.Adresse(), "petit:essai"), NkString(), Question("Bonjour"), rep,
							 [&](const NkString &) { ++morceaux; }));
	ASSERT_TRUE(Egal(rep.texte, "Réponse d'essai de petit:essai, sans modèle chargé."));
	ASSERT_TRUE(morceaux >= 5u);
	ASSERT_EQUAL(1, (int)essai.appels.Load());
	// Un modèle inconnu : le refus d'Ollama, lu comme « modèle absent ».
	NkReponseIA rep2;
	ASSERT_FALSE(NkIaDiscuter(VersService(svc.Adresse(), "inconnu:x"), NkString(), Question("Bonjour"), rep2,
							  [](const NkString &) {}));
	ASSERT_TRUE(rep2.diag == NkDiagIA::NK_MODELE_ABSENT);
	// /api/generate sans flux, /api/version, /api/show.
	const NkResultatHttpIA g = Http(svc.Adresse() + "/api/generate", "{\"model\":\"petit:essai\",\"prompt\":\"x\",\"stream\":false}");
	ASSERT_EQUAL(200, (int)g.statut);
	NkJsonDoc d;
	ASSERT_TRUE(d.Lire(g.corps));
	ASSERT_TRUE(Egal(d.TexteDe(d.Racine(), "response"), "Réponse d'essai de petit:essai, sans modèle chargé."));
	ASSERT_TRUE(d.Booleen(d.Membre(d.Racine(), "done")));
	const NkResultatHttpIA v = Http(svc.Adresse() + "/api/version", nullptr);
	ASSERT_EQUAL(200, (int)v.statut);
	ASSERT_TRUE(Contient(v.corps, "\"version\""));
	const NkResultatHttpIA s = Http(svc.Adresse() + "/api/show", "{\"model\":\"petit:essai\"}");
	ASSERT_EQUAL(200, (int)s.statut);
	ASSERT_TRUE(Contient(s.corps, "gemma4"));
	ASSERT_EQUAL(2, (int)svc.Conversations());
	// L'arrêt efface service.txt : les applications ne voient plus de service.
	svc.Arreter();
	ASSERT_FALSE(NkFile::Exists(NkIaFichierService().CStr()));
	ASSERT_TRUE(NkIaServiceAdresse().Empty());
	Finir(r);
}

// ── 2. `NKIa arreter` : le fichier service.stop est guetté ─────────────────────────────────────────
TEST_CASE(NKConverseService, FichierStop) {
	const NkString r = Preparer("stop");
	NkIaMoteurEssai essai;
	NkIaService svc;
	svc.moteurs.PushBack(&essai);
	NkString err;
	ASSERT_TRUE(svc.Demarrer(0u, err));
	ASSERT_FALSE(svc.ArretDemande());
	Ecrire(J(J(r, "u"), "service.stop"), "stop\n");
	NkChrono h;
	while (!svc.ArretDemande() && h.Elapsed().ToSeconds() < 3.0)
		NkChrono::Sleep(static_cast<int64>(20));
	ASSERT_TRUE(svc.ArretDemande());
	svc.Arreter();
	ASSERT_FALSE(NkFile::Exists(J(J(r, "u"), "service.stop").CStr()));
	ASSERT_FALSE(NkFile::Exists(NkIaFichierService().CStr()));
	Finir(r);
}

// ── 3. Un service.txt laissé par un service tué ne passe pas pour vivant ────────────────────────────
TEST_CASE(NKConverseService, PidMortIgnore) {
	const NkString r = Preparer("pid");
	const NkString f = J(J(r, "u"), "service.txt");
	Ecrire(f, "adresse = http://127.0.0.1:11488\npid = 2147483600\n");
	ASSERT_FALSE(NkIaProcessusVivant(2147483600u));
	ASSERT_TRUE(NkIaServiceAdresse().Empty());
	Ecrire(f, (NkString("adresse = http://127.0.0.1:11488\npid = ") + servicedetail::Entier(NkIaPidCourant()) + "\n").CStr());
	ASSERT_TRUE(NkIaProcessusVivant(NkIaPidCourant()));
	ASSERT_TRUE(Egal(NkIaServiceAdresse(), "http://127.0.0.1:11488"));
	// Un service vivant qui n'est pas nous : le démarrage refuse (Windows : le pid 4, le système, toujours vivant).
#if defined(_WIN32)
	Ecrire(f, "adresse = http://127.0.0.1:11488\npid = 4\n");
	NkIaService svc;
	NkString err;
	ASSERT_FALSE(svc.Demarrer(0u, err));
	ASSERT_TRUE(Contient(err, "déjà"));
#endif
	Finir(r);
}

// ── 4. La chaîne de nos applications : réglages lus, Ilyana active par le service, puis par le repli ──────
TEST_CASE(NKConverseService, ChaineDesApplications) {
	const NkString r = Preparer("chaine");
	const NkString dossier = J(r, "reglages");
	ASSERT_TRUE(Declarer(r, "ilyana", 100));
	NkVector<NkReglagesFournisseur> fs;
	NkString actif;
	// a. Sans service ni NKIa : listée, pas active (comme avant).
	NkIaLireReglages(dossier, fs, actif);
	ASSERT_TRUE(Fournisseur(fs, "nos-modeles") != nullptr);
	ASSERT_TRUE(actif.Empty());
	// b. Le service tourne : l'application parle à Ilyana par lui, en protocole d'Ollama.
	NkIaMoteurEssai essai;
	NkIaService svc;
	svc.moteurs.PushBack(&essai);
	NkString err;
	ASSERT_TRUE(svc.Demarrer(0u, err));
	NkIaLireReglages(dossier, fs, actif);
	ASSERT_TRUE(Egal(actif, "nos-modeles"));
	const NkReglagesFournisseur *n = Fournisseur(fs, "nos-modeles");
	ASSERT_TRUE(n && n->genre == NkGenreFournisseur::NK_OLLAMA && n->adresse == svc.Adresse());
	NkReponseIA rep;
	ASSERT_TRUE(n && NkIaDiscuter(*n, NkString(), Question("Qui es-tu ?"), rep, [](const NkString &) {}));
	ASSERT_TRUE(Egal(rep.texte, "Réponse d'essai de ilyana:latest, sans modèle chargé."));
	svc.Arreter();
	// c. Service arrêté, commande NKIa trouvée : le repli (NK_PROCESSUS par NKIa), toujours actif.
	const NkString faux = J(r, "NKIa_faux.exe");
	Ecrire(faux, "pas un vrai programme : seule sa présence compte ici");
	env::SetEnvVar("NK_IA_COMMANDE", faux.CStr());
	NkIaLireReglages(dossier, fs, actif);
	n = Fournisseur(fs, "nos-modeles");
	ASSERT_TRUE(Egal(actif, "nos-modeles"));
	ASSERT_TRUE(n && n->genre == NkGenreFournisseur::NK_PROCESSUS && n->adresse == faux);
	// d. Commande introuvable : retour au comportement d'avant.
	env::SetEnvVar("NK_IA_COMMANDE", J(r, "absent.exe").CStr());
	NkIaLireReglages(dossier, fs, actif);
	ASSERT_TRUE(actif.Empty());
	Finir(r);
}

// ── 5. Le relais vers Ollama (moteur = ollama), contre le faux Ollama des bancs : aucun modèle chargé ──────
TEST_CASE(NKConverseService, RelaisOllama) {
	const NkString r = Preparer("relais");
	NkFauxServeurIA ollama;
	NkFauxServeurIA::Modele fm;
	fm.nom = NkString("qwen-faux:7b");
	fm.outils = false;
	ollama.modeles.PushBack(fm);
	ollama.pauseMs = 0u;
	ASSERT_TRUE(ollama.Demarrer());
	const char *morceaux[3] = {"Je ", "suis ", "Ollama."};
	ollama.PousserTexte(morceaux, 3u);
	env::SetEnvVar("NK_IA_OLLAMA", ollama.Adresse().CStr());
	// Le manifeste d'Ollama, lu tel quel par le magasin.
	const char *hex = "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
	const NkString o = J(r, "ollama");
	Ecrire(J(J(o, "blobs"), (NkString("sha256-") + hex).CStr()), "abc");
	Ecrire(J(J(J(J(J(o, "manifests"), "registry.ollama.ai"), "library"), "qwen-faux"), "7b"),
		   (NkString("{\"layers\":[{\"mediaType\":\"application/vnd.ollama.image.model\",\"digest\":\"sha256:") + hex +
			"\",\"size\":3}]}")
			   .CStr());
	NkIaMoteurOllama relais;
	NkIaService svc;
	svc.ecrireFichier = false;
	svc.moteurs.PushBack(&relais);
	NkString err;
	ASSERT_TRUE(svc.Demarrer(0u, err));
	NkReponseIA rep;
	ASSERT_TRUE(NkIaDiscuter(VersService(svc.Adresse(), "qwen-faux:7b"), NkString(), Question("Qui es-tu ?"), rep,
							 [](const NkString &) {}));
	ASSERT_TRUE(Egal(rep.texte, "Je suis Ollama."));
	ASSERT_TRUE(Contient(ollama.DerniereRequete(), "Qui es-tu ?"));
	svc.Arreter();
	ollama.Arreter();
	Finir(r);
}

// ── 6. Le moteur par commande : les trous du gabarit, l'adaptateur et sa base, le format de NKBoltTrain ──────
TEST_CASE(NKConverseService, MoteurCommande) {
	const NkString r = Preparer("commande");
	ASSERT_TRUE(Declarer(r, "base:e4b", 0));
	ASSERT_TRUE(Declarer(r, "ilyana", 100, "adaptateur", "base:e4b"));
	NkVector<NkIaModele> ms;
	NkIaChercherModeles(ms);
	const int32 i = NkIaTrouverModele(ms, "ilyana");
	ASSERT_TRUE(i >= 0 && ms[static_cast<usize>(i)].complet);
	NkIaMoteurCommande c;
	ASSERT_FALSE(i >= 0 && c.Sait(ms[static_cast<usize>(i)])); // sans gabarit, il ne sait pas
#if defined(_WIN32)
	// Le « moteur » est cmd : il écrit dans la sortie les chemins qu'il a reçus. Aucun modèle n'est lu.
	env::SetEnvVar("NK_IA_MOTEUR_NKINFER", "cmd.exe /c echo poids={poids} adaptateur={adaptateur} tokens={tokens}> \"{sortie}\"");
	ASSERT_TRUE(i >= 0 && c.Sait(ms[static_cast<usize>(i)]));
	NkIaDemandeService d;
	d.modele = NkString("ilyana");
	NkIaMessageService u;
	u.role = NkString("user");
	u.contenu = NkString("Qui es-tu ?");
	d.messages.PushBack(u);
	d.tokens = 64;
	NkString texte, e;
	ASSERT_TRUE(i >= 0 && c.Generer(ms[static_cast<usize>(i)], d, [&](const NkString &t) { texte.Append(t); return true; }, e));
	ASSERT_TRUE(Contient(texte, "base:e4b.gguf"));
	ASSERT_TRUE(Contient(texte, "ilyana.gguf"));
	ASSERT_TRUE(Contient(texte, "tokens=64"));
#endif
	// Le format de NKBoltTrain --repondre : une ligne, quatre champs ; la réponse « 1 | ... », « \n » échappés.
	NkIaDemandeService q;
	NkIaMessageService m1, m2, m3;
	m1.role = NkString("user");
	m1.contenu = NkString("Salut\nça va ?");
	m2.role = NkString("assistant");
	m2.contenu = NkString("Oui | merci");
	m3.role = NkString("user");
	m3.contenu = NkString("Qui es-tu ?");
	q.messages.PushBack(m1);
	q.messages.PushBack(m2);
	q.messages.PushBack(m3);
	ASSERT_TRUE(Egal(NkIaMoteurCommande::Questions(q), "1 | fr | discuter | Salut ça va ? => Oui / merci => Qui es-tu ?\n"));
	ASSERT_TRUE(Egal(NkIaMoteurCommande::LireQuestions(NkString("1 | Je suis Ilyana.\\nEt toi ?\n")), "Je suis Ilyana.\nEt toi ?"));
	Finir(r);
}

// ── 8. Les défauts écrits en dur (NKCraft, Unkeny...) passent par le magasin, sans rien casser ────────────
TEST_CASE(NKConverseService, DefautsDesApplications) {
	const NkString r = Preparer("defauts");
	// a. Magasin vide : la constante d'avant, aucun gabarit.
	NkString m;
	ASSERT_TRUE(Egal(NkIaModeleLocalParDefaut("qwen2.5:7b-instruct"), "qwen2.5:7b-instruct"));
	ASSERT_TRUE(NkIaGabaritDuMagasin(64, &m).Empty());
	ASSERT_TRUE(m.Empty());
	// b. Un défaut servi par Ollama : il remplace la constante ; pas de gabarit (Ollama le sert déjà).
	const char *hex = "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
	const NkString o = J(r, "ollama");
	Ecrire(J(J(o, "blobs"), (NkString("sha256-") + hex).CStr()), "abc");
	Ecrire(J(J(J(J(J(o, "manifests"), "registry.ollama.ai"), "library"), "qwen-faux"), "7b"),
		   (NkString("{\"layers\":[{\"mediaType\":\"application/vnd.ollama.image.model\",\"digest\":\"sha256:") + hex +
			"\",\"size\":3}]}")
			   .CStr());
	ASSERT_TRUE(NkIaEcrireDefaut(NkString("qwen-faux:7b")));
	ASSERT_TRUE(Egal(NkIaModeleLocalParDefaut("qwen2.5:7b-instruct"), "qwen-faux:7b"));
	ASSERT_TRUE(NkIaGabaritDuMagasin(64, &m).Empty());
	// c. Ilyana (notre moteur) est le défaut : la constante qui part chez Ollama reste (il ne la connaît pas),
	//    l'affichage la nomme, et le gabarit passe par NKIa dès que la commande est trouvée.
	ASSERT_TRUE(Declarer(r, "ilyana", 100));
	ASSERT_TRUE(NkIaEcrireDefaut(NkString("ilyana")));
	ASSERT_TRUE(Egal(NkIaModeleLocalParDefaut("qwen2.5:7b-instruct"), "qwen2.5:7b-instruct"));
	ASSERT_TRUE(Egal(NkIaModeleLocalParDefaut("qwen2.5:7b-instruct", false), "ilyana:latest"));
	env::SetEnvVar("NK_IA_COMMANDE", J(r, "absent.exe").CStr());
	ASSERT_TRUE(NkIaGabaritDuMagasin(64, &m).Empty()); // NKIa introuvable : l'application garde le sien
	const NkString faux = J(r, "NKIa_faux.exe");
	Ecrire(faux, "seule sa présence compte ici");
	env::SetEnvVar("NK_IA_COMMANDE", faux.CStr());
	const NkString g = NkIaGabaritDuMagasin(64, &m);
	ASSERT_TRUE(Egal(m, "ilyana:latest"));
	ASSERT_TRUE(Contient(g, faux.CStr()));
	ASSERT_TRUE(Contient(g, "--invite \"{invite}\" --sortie \"{sortie}\" --tokens=64"));
	ASSERT_FALSE(Contient(g, "--modele")); // la puce de l'application (NK_IA_MODELE) reste maîtresse
	Finir(r);
}

// ── 9. (19/12/2026, ilyana-partout-3) Le défaut local que le panneau IA du kit reçoit (NkAiConnexionServices) ──────
TEST_CASE(NKConverseService, DefautLocalDuKit) {
	const NkString r = Preparer("defaut_kit");
	NkString m, a, p;
	// a. Magasin vide : rien, l'application garde son modèle.
	ASSERT_FALSE(NkIaDefautLocal(m, a, p));
	ASSERT_TRUE(m.Empty() && a.Empty() && p.Empty());
	// b. Un défaut servi par Ollama : son nom, sans adresse (celle d'Ollama reste à l'application).
	const char *hex = "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
	const NkString o = J(r, "ollama");
	Ecrire(J(J(o, "blobs"), (NkString("sha256-") + hex).CStr()), "abc");
	Ecrire(J(J(J(J(J(o, "manifests"), "registry.ollama.ai"), "library"), "qwen-faux"), "7b"),
		   (NkString("{\"layers\":[{\"mediaType\":\"application/vnd.ollama.image.model\",\"digest\":\"sha256:") + hex +
			"\",\"size\":3}]}")
			   .CStr());
	ASSERT_TRUE(NkIaEcrireDefaut(NkString("qwen-faux:7b")));
	ASSERT_TRUE(NkIaDefautLocal(m, a, p));
	ASSERT_TRUE(Egal(m, "qwen-faux:7b") && Egal(p, "ollama") && a.Empty());
	// c. Ilyana (notre moteur), NKIa introuvable : rien (le kit garde le modèle d'avant).
	ASSERT_TRUE(Declarer(r, "ilyana", 100));
	ASSERT_TRUE(NkIaEcrireDefaut(NkString("ilyana")));
	env::SetEnvVar("NK_IA_COMMANDE", J(r, "absent.exe").CStr());
	ASSERT_FALSE(NkIaDefautLocal(m, a, p));
	// d. NKIa trouvé, service arrêté : « a-lancer », au port de notre service.
	const NkString faux = J(r, "NKIa_faux.exe");
	Ecrire(faux, "seule sa présence compte ici");
	env::SetEnvVar("NK_IA_COMMANDE", faux.CStr());
	ASSERT_TRUE(NkIaDefautLocal(m, a, p));
	ASSERT_TRUE(Egal(m, "ilyana:latest") && Egal(p, "a-lancer") && Egal(a, "http://127.0.0.1:11488"));
	// e. Le service tourne : son adresse ; une adresse hors de 127.0.0.1 n'est jamais crue.
	env::SetEnvVar("NK_IA_SERVICE", "http://127.0.0.1:11999");
	ASSERT_TRUE(NkIaDefautLocal(m, a, p));
	ASSERT_TRUE(Egal(p, "service") && Egal(a, "http://127.0.0.1:11999"));
	env::SetEnvVar("NK_IA_SERVICE", "http://192.168.1.20:11488");
	ASSERT_TRUE(NkIaDefautLocal(m, a, p));
	ASSERT_TRUE(Egal(p, "a-lancer"));
	env::SetEnvVar("NK_IA_SERVICE", "");
	Finir(r);
}

// ── 7. L'isolement des bancs : un dossier de réglages à part, sans NK_IA_MODELES => un magasin JETABLE ──────
TEST_CASE(NKConverseService, IsolementDesBancs) {
	const NkString r = Preparer("isolement");
	env::SetEnvVar("NK_IA_MODELES", "");
	env::SetEnvVar("NK_IA_MODELE", "ilyana"); // un défaut posé sur la machine : le banc ne le voit pas
	const NkString dossier = J(r, "banc_reglages");
	NkVector<NkReglagesFournisseur> fs;
	NkString actif;
	NkIaLireReglages(dossier, fs, actif);
	ASSERT_TRUE(NkIaMagasinUtilisateur() == J(dossier, "modeles"));
	ASSERT_TRUE(magasindetail::Env("NK_IA_MODELE").Empty());
	ASSERT_EQUAL(4, (int)fs.Size());
	// Le dossier de l'utilisateur (nos applications) n'isole rien : rien n'est lu ici, seul l'environnement compte.
	env::SetEnvVar("NK_IA_MODELES", "");
	NkIaIsolerMagasin(NkIaDossierUtilisateur());
	ASSERT_TRUE(magasindetail::Env("NK_IA_MODELES").Empty());
	// Un NK_IA_MODELES déjà posé par le banc est respecté.
	env::SetEnvVar("NK_IA_MODELES", J(r, "u").CStr());
	NkIaIsolerMagasin(dossier);
	ASSERT_TRUE(NkIaMagasinUtilisateur() == J(r, "u"));
	Finir(r);
}
