// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// Banc d'Ilyana v3 dans nos outils (25/12/2026, ilyana-outils-1) : NkConverseMagasin.h (NkIaModeleParDefaut,
// NkIaRequestedModelMissing) et ses lecteurs de NkConverseFournisseurs.h (NkIaDefautLocal pour le panneau IA du kit,
// NkIaLireReglages pour UnkenyEditor, NKCraft, NKUIDesign, NKLettering, NkAnimaEditor, NkIaModeleLocalParDefaut,
// NkIaGabaritDuMagasin), puis le service de nos modèles (NkConverseService.h) avec le client de production.
//
// CE QUE LE BANC EXIGE (Rodolf, 25/12 vers 3 h 40 : Ilyana « directement presente dans nos outils en local ») :
//   1. Ilyana v3 déclarée dans le magasin est CHOISISSABLE : listée par le service (/api/tags) et servie sous son
//      nom ; le défaut du magasin (ilyana:latest, priorité 100) NE CHANGE PAS ;
//   2. demandée et absente (disque débranché, nom faux), elle est REFUSÉE EN LA NOMMANT ; aucun outil ne prend un
//      autre modèle à sa place sans le dire.
// Tout se passe dans un dossier temporaire (nkconverse_demande_absente_*) ; réseau 127.0.0.1 seulement ; AUCUN modèle
// chargé : le moteur d'essai répond une phrase fixe.
//
// CONTRE-ÉPREUVE : NK_IA_MAGASIN_MUTATION=demande-absente-repli (l'ancien repli muet sur le défaut suivant) doit
// faire rougir DemandeAbsenteNommee.
// -----------------------------------------------------------------------------
#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>
#include "NKConverse/NkConverseService.h"

using namespace nkentseu;
using namespace nkentseu::converse;

namespace {
	bool Has(const NkString &s, const char *part) {
		return s.Find(part) != NkString::npos;
	}
	NkString Join(const NkString &a, const char *b) {
		return (NkPath(a.CStr()) / b).ToString();
	}
	NkString Prepare(const char *name) {
		const NkString r = Join(NkDirectory::GetTempDirectory().ToString(), (NkString("nkconverse_demande_absente_") + name).CStr());
		if (NkDirectory::Exists(r.CStr()))
			NkDirectory::Delete(r.CStr(), true);
		NkDirectory::CreateRecursive(Join(r, "u").CStr());
		env::SetEnvVar("NK_IA_MODELES", Join(r, "u").CStr());
		env::SetEnvVar("NK_IA_MODELES_PLUS", Join(r, "partage").CStr());
		env::SetEnvVar("OLLAMA_MODELS", Join(r, "ollama").CStr());
		env::SetEnvVar("NK_IA_MODELE", "");
		env::SetEnvVar("NK_IA_SERVICE", "");
		env::SetEnvVar("NK_IA_COMMANDE", Join(r, "absent.exe").CStr());
		return r;
	}
	void Finish(const NkString &r) {
		env::SetEnvVar("NK_IA_MODELES", "");
		env::SetEnvVar("NK_IA_MODELES_PLUS", "");
		env::SetEnvVar("OLLAMA_MODELS", "");
		env::SetEnvVar("NK_IA_MODELE", "");
		env::SetEnvVar("NK_IA_SERVICE", "");
		env::SetEnvVar("NK_IA_COMMANDE", "");
		NkDirectory::Delete(r.CStr(), true);
	}
	void WriteText(const NkString &path, const char *text) {
		NkDirectory::CreateRecursive(NkPath(path.CStr()).GetParent().ToString().CStr());
		NkFile::WriteAllText(path.CStr(), text);
	}
	/// Un modèle de NOTRE moteur (nkinfer) aux petits « poids » de texte, comme les vrais manifestes du magasin :
	/// la base Bolt E4B (gguf), puis les adaptateurs d'Ilyana sur elle.
	bool Declare(const NkString &r, const char *name, const char *format, int32 priority, const char *base, NkString *file = nullptr) {
		const NkString weights = Join(r, (NkString(name) + ".gguf").CStr());
		WriteText(weights, name);
		if (file)
			*file = weights;
		NkIaModele m;
		NkIaNomEtiquette(name, m.nom, m.etiquette);
		m.format = NkString(format);
		m.moteur = NkString("nkinfer");
		m.architecture = NkString("gemma4");
		m.priorite = priority;
		m.base = NkString(base);
		NkIaFichierModele f;
		f.role = NkString(m.format == "adaptateur" ? "adaptateur" : "poids");
		f.chemin = weights;
		m.fichiers.PushBack(f);
		NkString err;
		return NkIaDeclarerModele(m, Join(r, "u"), err);
	}
	const NkReglagesFournisseur *Provider(const NkVector<NkReglagesFournisseur> &fs, const char *id) {
		for (usize i = 0; i < fs.Size(); ++i)
			if (fs[i].id == id)
				return &fs[i];
		return nullptr;
	}
	NkReglagesFournisseur ToService(const NkString &address, const char *model) {
		NkReglagesFournisseur f;
		f.id = NkString("nos-modeles");
		f.genre = NkGenreFournisseur::NK_OLLAMA;
		f.adresse = address;
		f.modele = NkString(model);
		return f;
	}
	NkRequeteIA Question(const char *text) {
		NkRequeteIA q;
		NkMessageIA m;
		m.role = NkRoleIA::NK_UTILISATEUR;
		m.texte = NkString(text);
		q.messages.PushBack(m);
		q.outilsNatifs = false;
		return q;
	}
} // namespace

// ── 1. Demandée et absente : rendue sous son nom, refusée en la nommant, jamais remplacée ──────────────────────────
TEST_CASE(NKConverseDemandeAbsente, DemandeAbsenteNommee) {
	const NkString r = Prepare("nommee");
	NkString v3File;
	ASSERT_TRUE(Declare(r, "nemotron-bolt:e4b", "gguf", 0, ""));
	ASSERT_TRUE(Declare(r, "ilyana", "adaptateur", 100, "nemotron-bolt:e4b"));
	ASSERT_TRUE(Declare(r, "ilyana:v3", "adaptateur", 0, "nemotron-bolt:e4b", &v3File));
	NkVector<NkIaModele> ms;
	NkIaChercherModeles(ms);
	NkString why;
	// a. Personne ne demande rien : le défaut reste ilyana:latest (priorité 100), v3 est listée, complète, pas imposée.
	ASSERT_TRUE(NkIaModeleParDefaut(ms, &why) == "ilyana:latest");
	int32 idx = -1;
	ASSERT_FALSE(NkIaRequestedModelMissing(ms, NkString("ilyana:v3"), idx));
	ASSERT_TRUE(idx >= 0 && ms[static_cast<usize>(idx)].complet);
	// b. v3 demandée (NK_IA_MODELE, la puce d'une application) et présente : choisie.
	env::SetEnvVar("NK_IA_MODELE", "ilyana:v3");
	ASSERT_TRUE(NkIaModeleParDefaut(ms, &why) == "ilyana:v3");
	// c. Son adaptateur disparaît (le disque E: débranché) : v3 INCOMPLÈTE, rendue sous son nom, refusée en la nommant.
	NkFile::Delete(v3File.CStr());
	NkIaChercherModeles(ms);
	ASSERT_TRUE(NkIaModeleParDefaut(ms, &why) == "ilyana:v3");
	ASSERT_TRUE(Has(why, "REFUS") && Has(why, "ilyana:v3") && Has(why, "incomplet"));
	ASSERT_TRUE(NkIaRequestedModelMissing(ms, NkString("ilyana:v3"), idx) && idx >= 0);
	// d. Un nom faux (la contre-épreuve du mandat) : rendu tel quel, « introuvable ».
	env::SetEnvVar("NK_IA_MODELE", "ilyana:v9");
	ASSERT_TRUE(NkIaModeleParDefaut(ms, &why) == "ilyana:v9");
	ASSERT_TRUE(Has(why, "REFUS") && Has(why, "ilyana:v9") && Has(why, "introuvable"));
	ASSERT_TRUE(NkIaRequestedModelMissing(ms, NkString("ilyana:v9"), idx) && idx < 0);
	// e. Le panneau IA du kit (NkAiConnexionServices::defautLocal) : le nom faux, vers NOTRE service, même sans NKIa.
	NkString m, a, p;
	ASSERT_TRUE(NkIaDefautLocal(m, a, p));
	ASSERT_TRUE(m == "ilyana:v9" && p == "a-lancer" && a == "http://127.0.0.1:11488");
	// f. Les réglages partagés (UnkenyEditor, NKCraft...) : « nos-modeles » porte le nom faux, le libellé dit ABSENT,
	//    il est actif ; Ollama local ne reçoit rien à sa place.
	NkVector<NkReglagesFournisseur> fs;
	NkString active;
	NkIaLireReglages(Join(r, "reglages"), fs, active);
	const NkReglagesFournisseur *ours = Provider(fs, "nos-modeles");
	ASSERT_TRUE(ours != nullptr);
	ASSERT_TRUE(ours && ours->modele == "ilyana:v9");
	ASSERT_TRUE(ours && Has(ours->nom, "ABSENT") && Has(ours->nom, "introuvable"));
	ASSERT_TRUE(active == "nos-modeles");
	ASSERT_TRUE(Provider(fs, "ollama-local") && Provider(fs, "ollama-local")->modele.Empty());
	// g. La constante d'une application (« qwen2.5:7b-instruct ») ne reprend pas la main en silence.
	ASSERT_TRUE(NkIaModeleLocalParDefaut("qwen2.5:7b-instruct") == "ilyana:v9");
	// h. Le gabarit NKIa (NKCraft) : NKIa la refusera en la nommant.
	const NkString fakeNkia = Join(r, "NKIa_faux.exe");
	WriteText(fakeNkia, "seule sa présence compte ici");
	env::SetEnvVar("NK_IA_COMMANDE", fakeNkia.CStr());
	NkString chosen;
	ASSERT_FALSE(NkIaGabaritDuMagasin(64, &chosen).Empty());
	ASSERT_TRUE(chosen == "ilyana:v9");
	// i. La même demande écrite dans reglages.txt (NKIa defaut), sans NK_IA_MODELE : la même règle.
	env::SetEnvVar("NK_IA_MODELE", "");
	WriteText(Join(Join(r, "u"), "reglages.txt"), "defaut = ilyana:v3\n");
	ASSERT_TRUE(NkIaModeleParDefaut(ms, &why) == "ilyana:v3");
	ASSERT_TRUE(Has(why, "reglages.txt") && Has(why, "incomplet"));
	Finish(r);
}

// ── 2. Le service de nos modèles : v3 servie sous son nom une fois déclarée ; un nom absent refusé EN LE NOMMANT ─────
TEST_CASE(NKConverseDemandeAbsente, ServiceNommeLeModele) {
	const NkString r = Prepare("service");
	ASSERT_TRUE(Declare(r, "nemotron-bolt:e4b", "gguf", 0, ""));
	ASSERT_TRUE(Declare(r, "ilyana", "adaptateur", 100, "nemotron-bolt:e4b"));
	NkIaMoteurEssai engine;
	NkIaService svc;
	svc.moteurs.PushBack(&engine);
	NkString err;
	ASSERT_TRUE(svc.Demarrer(0u, err));
	// a. v3 pas encore déclarée : refus nommé (le texte d'Ollama, lu comme NK_MODELE_ABSENT), aucune réponse d'un autre.
	NkReponseIA rep;
	ASSERT_FALSE(NkIaDiscuter(ToService(svc.Adresse(), "ilyana:v3"), NkString(), Question("Qui es-tu ?"), rep,
							  [](const NkString &) {}));
	ASSERT_TRUE(rep.diag == NkDiagIA::NK_MODELE_ABSENT);
	ASSERT_TRUE(Has(rep.erreur, "ilyana:v3"));
	ASSERT_TRUE(Has(rep.erreur, "NKIa liste") && !Has(rep.erreur, "ollama pull")); // pas le faux conseil d'Ollama
	ASSERT_TRUE(rep.texte.Empty());
	ASSERT_EQUAL(0, (int)engine.appels.Load());
	// b. Déclarée (ce que fait poser_ilyana_v3.sh dans le vrai magasin) : listée et servie sous SON nom.
	ASSERT_TRUE(Declare(r, "ilyana:v3", "adaptateur", 0, "nemotron-bolt:e4b"));
	NkVector<NkConverseModeleInfo> list;
	NkString reason;
	ASSERT_TRUE(NkIaListerModeles(ToService(svc.Adresse(), "ilyana:v3"), NkString(), list, reason) == NkDiagIA::NK_OK);
	bool seen = false;
	for (usize i = 0; i < list.Size(); ++i)
		seen = seen || list[i].nom == "ilyana:v3";
	ASSERT_TRUE(seen);
	NkReponseIA rep2;
	ASSERT_TRUE(NkIaDiscuter(ToService(svc.Adresse(), "ilyana:v3"), NkString(), Question("Qui es-tu ?"), rep2,
							 [](const NkString &) {}));
	ASSERT_TRUE(Has(rep2.texte, "ilyana:v3"));
	// c. Le défaut du magasin n'a pas bougé.
	NkVector<NkIaModele> ms;
	NkIaChercherModeles(ms);
	ASSERT_TRUE(NkIaModeleParDefaut(ms) == "ilyana:latest");
	svc.Arreter();
	Finish(r);
}
