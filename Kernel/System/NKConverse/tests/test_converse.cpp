// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// Suite de NKConverse (13/12/2026). Avant elle, le module n'etait eprouve que par les bancs
// des applications. Ici : rien de reseau, aucun service payant ; des fichiers locaux
// (prefixe nkconverse_test_, effaces a la fin de chaque cas) et un processus local (copie
// de fichier). Les chaines se comparent par strcmp / strstr (fonctions C, pas de std::).
// -----------------------------------------------------------------------------
#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKConverse/NkConverseChatAsync.h" // tire NkConverseChat.h, qui tire NkConverse.h

#include <cstring>

using namespace nkentseu;
using namespace nkentseu::converse;

namespace {
	bool Egal(const NkString &s, const char *attendu) {
		return strcmp(s.Data() ? s.Data() : "", attendu) == 0;
	}
	bool Contient(const NkString &s, const char *morceau) {
		return strstr(s.Data() ? s.Data() : "", morceau) != nullptr;
	}
	void Nettoyer(const char *chemin) {
		if (NkFile::Exists(chemin))
			NkFile::Delete(chemin);
	}
	NkConverseRequest Requete(const char *prompt, const char *catalog, const char *doc, const char *demande) {
		NkConverseRequest r;
		r.prompt = NkString(prompt);
		r.catalog = NkString(catalog);
		r.currentDoc = NkString(doc);
		r.demande = NkString(demande);
		return r;
	}
} // namespace

// ── Requete et reponse : les valeurs par defaut disent « rien n'a eu lieu » ─────────────
TEST_CASE(NKConverse, RequeteEtReponseParDefaut) {
	NkConverseRequest r;
	ASSERT_EQUAL(0, (int)r.prompt.Length());
	ASSERT_EQUAL(0, (int)r.demande.Length());
	NkConverseReply rep;
	ASSERT_FALSE(rep.success);
	ASSERT_EQUAL(0, (int)rep.text.Length());
}

// ── Le dorsal en conserve : il rend ce qu'on a pose, et compte ses appels ───────────────
TEST_CASE(NKConverse, DorsalConserve) {
	NkConverseBackendConserve d;
	d.canned = NkString("bonjour");
	NkConverseRequest r;
	NkConverseReply rep;
	ASSERT_TRUE(d.IsAvailable());
	ASSERT_TRUE(d.Complete(r, rep));
	ASSERT_TRUE(rep.success);
	ASSERT_TRUE(Egal(rep.text, "bonjour"));
	ASSERT_EQUAL(1, (int)d.calls);
	ASSERT_TRUE(strcmp(d.Name(), "conserve") == 0);

	// Rien de pose : un refus NOMME, pas un succes vide.
	NkConverseBackendConserve vide;
	NkConverseReply rep2;
	ASSERT_FALSE(vide.Complete(r, rep2));
	ASSERT_FALSE(rep2.success);
	ASSERT_TRUE(Contient(rep2.error, "rien a rendre"));

	// Indisponible : refuse meme avec une reponse posee.
	NkConverseBackendConserve eteint;
	eteint.canned = NkString("x");
	eteint.available = false;
	NkConverseReply rep3;
	ASSERT_FALSE(eteint.IsAvailable());
	ASSERT_FALSE(eteint.Complete(r, rep3));
}

// ── Le dorsal fichier : il ecrit l'invite complete et relit la reponse ──────────────────
TEST_CASE(NKConverse, DorsalFichier) {
	NkConverseBackendFichier d;
	d.promptPath = NkString("nkconverse_test_fichier_invite.txt");
	d.replyPath = NkString("nkconverse_test_fichier_reponse.txt");
	Nettoyer(d.promptPath.Data());
	Nettoyer(d.replyPath.Data());

	const NkConverseRequest r = Requete("FORMAT", "CATALOGUE", "DOCUMENT", "FAIS-MOI UN BOUTON");

	// 1. Pas de fichier de reponse : refus nomme, mais l'invite est ecrite.
	NkConverseReply rep;
	ASSERT_FALSE(d.Complete(r, rep));
	ASSERT_TRUE(Contient(rep.error, "nkconverse_test_fichier_reponse.txt"));
	ASSERT_TRUE(NkFile::Exists(d.promptPath.Data()));
	const NkString ecrit = NkFile::ReadAllText(d.promptPath.Data());
	ASSERT_TRUE(Contient(ecrit, "FORMAT"));
	ASSERT_TRUE(Contient(ecrit, "--- composants declares ---"));
	ASSERT_TRUE(Contient(ecrit, "CATALOGUE"));
	ASSERT_TRUE(Contient(ecrit, "--- document courant ---"));
	ASSERT_TRUE(Contient(ecrit, "DOCUMENT"));
	ASSERT_TRUE(Contient(ecrit, "FAIS-MOI UN BOUTON"));
	// L'invite memorisee est celle qui est partie, octet pour octet.
	ASSERT_TRUE(Egal(d.DerniereInvite(), ecrit.Data()));

	// 2. La reponse est posee : elle est relue telle quelle.
	NkFile::WriteAllText(d.replyPath.Data(), "REPONSE DU MODELE");
	NkConverseReply rep2;
	ASSERT_TRUE(d.Complete(r, rep2));
	ASSERT_TRUE(rep2.success);
	ASSERT_TRUE(Egal(rep2.text, "REPONSE DU MODELE"));

	// 3. Fichier de reponse vide : refus, pas un succes.
	NkFile::WriteAllText(d.replyPath.Data(), "");
	NkConverseReply rep3;
	ASSERT_FALSE(d.Complete(r, rep3));
	ASSERT_TRUE(Contient(rep3.error, "vide"));

	ASSERT_TRUE(d.IsAvailable());
	ASSERT_TRUE(strcmp(d.Name(), "fichier") == 0);
	Nettoyer(d.promptPath.Data());
	Nettoyer(d.replyPath.Data());
}

// ── L'assemblage de la requete (dorsal processus) : sections et ordre ───────────────────
TEST_CASE(NKConverse, AssemblageDeLaRequete) {
	NkString full;
	NkConverseBackendProcessus::EcrireRequete(Requete("P", "C", "D", "Q"), full);
	const char *s = full.Data();
	const char *pc = strstr(s, "--- composants declares ---");
	const char *pd = strstr(s, "--- document courant ---");
	const char *pq = strstr(s, "--- ce que je te demande maintenant ---");
	ASSERT_TRUE(pc != nullptr && pd != nullptr && pq != nullptr);
	// La demande vient EN DERNIER, apres le document (mesure du 20/09 citee dans l'en-tete).
	ASSERT_TRUE(pc < pd);
	ASSERT_TRUE(pd < pq);

	// Sections vides : elles ne sont pas ecrites.
	NkString court;
	NkConverseBackendProcessus::EcrireRequete(Requete("P", "", "", ""), court);
	ASSERT_TRUE(Egal(court, "P"));
}

TEST_CASE(NKConverse, RemplirChaqueOccurrence) {
	NkString s("{a} et {a} et {b}");
	NkConverseBackendProcessus::Remplir(s, "{a}", "X");
	ASSERT_TRUE(Egal(s, "X et X et {b}"));
}

// ── Le dorsal processus : un vrai processus local (copie de fichier) ────────────────────
TEST_CASE(NKConverse, DorsalProcessus) {
	NkConverseBackendProcessus d;
	d.nom = NkString("copie-locale");
	d.invitePath = NkString("nkconverse_test_proc_invite.txt");
	d.sortiePath = NkString("nkconverse_test_proc_sortie.txt");
	Nettoyer(d.invitePath.Data());
	Nettoyer(d.sortiePath.Data());
	const NkConverseRequest r = Requete("PROMPT-PROC", "", "", "");

	// 1. Sans gabarit : refus nomme, indisponible.
	NkConverseReply rien;
	ASSERT_FALSE(d.IsAvailable());
	ASSERT_FALSE(d.Complete(r, rien));
	ASSERT_TRUE(Contient(rien.error, "REFUS"));

	// 2. Le « modele » est une copie : la sortie est l'invite.
#if defined(_WIN32)
	d.gabarit = NkString("cmd /c copy /Y {invite} {sortie}");
#else
	d.gabarit = NkString("cp {invite} {sortie}");
#endif
	ASSERT_TRUE(d.IsAvailable());
	NkConverseReply rep;
	ASSERT_TRUE(d.Complete(r, rep));
	ASSERT_TRUE(rep.success);
	ASSERT_EQUAL(0, (int)d.dernierCode);
	ASSERT_TRUE(Contient(rep.text, "PROMPT-PROC"));
	ASSERT_TRUE(Egal(d.DerniereInvite(), "PROMPT-PROC"));
	ASSERT_TRUE(strcmp(d.Name(), "copie-locale") == 0);

	// 3. Un processus qui n'ecrit rien : la sortie d'un lancement precedent ne doit PAS
	//    passer pour la reponse (garde « effacer la sortie avant »).
	NkFile::WriteAllText(d.sortiePath.Data(), "RELIQUAT");
#if defined(_WIN32)
	d.gabarit = NkString("cmd /c exit 3");
#else
	d.gabarit = NkString("exit 3");
#endif
	NkConverseReply echec;
	ASSERT_FALSE(d.Complete(r, echec));
	ASSERT_FALSE(echec.success);
	ASSERT_TRUE(Contient(echec.error, "REFUS"));
	ASSERT_EQUAL(0, (int)echec.text.Length());

	Nettoyer(d.invitePath.Data());
	Nettoyer(d.sortiePath.Data());
}

// ── La conversation : tours, historique, transcription, invite ──────────────────────────
TEST_CASE(NKConverse, ConversationTours) {
	NkConverseConversation c;
	c.sujet = NkString("un tableau de bord");
	ASSERT_TRUE(c.Vide());
	NkConverseBackendConserve d;
	d.canned = NkString("Quel public vise-t-il ?");

	NkString erreur;
	ASSERT_TRUE(c.Envoyer(&d, "Je veux un tableau de bord", erreur));
	ASSERT_EQUAL(2, (int)c.Count());
	ASSERT_TRUE(c.Tours()[0].qui == NkQui::Moi);
	ASSERT_TRUE(c.Tours()[1].qui == NkQui::IA);
	ASSERT_TRUE(Egal(c.Tours()[1].texte, "Quel public vise-t-il ?"));

	// Le second tour embarque l'historique dans l'invite envoyee.
	d.canned = NkString("Merci.");
	ASSERT_TRUE(c.Envoyer(&d, "Les eleves", erreur));
	ASSERT_EQUAL(4, (int)c.Count());
	NkString invite;
	c.BatirInvite(invite);
	ASSERT_TRUE(Contient(invite, "Sujet : un tableau de bord"));
	ASSERT_TRUE(Contient(invite, "moi> Je veux un tableau de bord"));
	ASSERT_TRUE(Contient(invite, "ia> Quel public vise-t-il ?"));
	ASSERT_TRUE(Contient(invite, "moi> Les eleves"));
	ASSERT_EQUAL(2, (int)d.calls);

	NkString transcrit;
	c.Transcrire(transcrit);
	ASSERT_TRUE(Contient(transcrit, "ia> Merci.\n"));

	c.Effacer();
	ASSERT_TRUE(c.Vide());
}

TEST_CASE(NKConverse, ConversationRefus) {
	NkConverseConversation c;
	NkString erreur;
	NkConverseBackendConserve d;
	d.canned = NkString("x");

	// Invite vide : refus, aucun tour ajoute, dorsal non appele.
	ASSERT_FALSE(c.Envoyer(&d, "", erreur));
	ASSERT_TRUE(Contient(erreur, "vide"));
	ASSERT_TRUE(c.Vide());
	ASSERT_EQUAL(0, (int)d.calls);

	// Pas de dorsal : refus nomme (le tour de l'humain est gardé).
	ASSERT_FALSE(c.Envoyer(nullptr, "bonjour", erreur));
	ASSERT_TRUE(Contient(erreur, "aucun dorsal"));
	ASSERT_EQUAL(1, (int)c.Count());

	// Dorsal qui n'a rien a rendre : l'erreur du dorsal est rapportee, pas de tour IA.
	NkConverseBackendConserve muet;
	ASSERT_FALSE(c.Envoyer(&muet, "encore", erreur));
	ASSERT_TRUE(Contient(erreur, "rien a rendre"));
	ASSERT_EQUAL(2, (int)c.Count());
	ASSERT_TRUE(c.Tours()[1].qui == NkQui::Moi);
}

TEST_CASE(NKConverse, EchappementDesTours) {
	NkString echappe;
	NkEchapper(NkString("a\\b\nc\rd"), echappe);
	ASSERT_TRUE(Egal(echappe, "a\\\\b\\ncd"));
	NkString retour;
	NkDesechapper(echappe.Data(), retour);
	ASSERT_TRUE(Egal(retour, "a\\b\ncd"));
	ASSERT_TRUE(NkQuiParse("ia") == NkQui::IA);
	ASSERT_TRUE(NkQuiParse("moi") == NkQui::Moi);
	ASSERT_TRUE(strcmp(NkQuiNom(NkQui::IA), "ia") == 0);
}

// ── L'appel non bloquant : lancer, voir « en cours », recolter, refuser le double lancement ──
namespace {
	// Attend la fin au plus ~5 s, par pas de 10 ms ; rend vrai si recolte.
	bool Attendre(NkEnvoiAsync &e, NkString &texte, NkString &erreur, bool &reussi) {
		for (int i = 0; i < 500; ++i) {
			if (e.Recolter(texte, erreur, reussi))
				return true;
			NkChrono::Sleep((int64)10);
		}
		return false;
	}
} // namespace

TEST_CASE(NKConverse, AppelNonBloquant) {
	NkDorsalLent lent;
	lent.millisecondes = 150;
	lent.reponse = NkString("fini en retard");
	NkEnvoiAsync e;
	NkString pourquoi;

	ASSERT_FALSE(e.EnCours());
	ASSERT_TRUE(e.Lancer(&lent, NkString("invite"), pourquoi));
	ASSERT_TRUE(e.EnCours());

	// L'appelant n'est PAS gele : la reponse n'est pas la, et un second lancement est refuse.
	NkString texte, erreur;
	bool reussi = false;
	ASSERT_FALSE(e.Recolter(texte, erreur, reussi));
	ASSERT_FALSE(e.Lancer(&lent, NkString("autre"), pourquoi));
	ASSERT_TRUE(Contient(pourquoi, "deja en cours"));

	ASSERT_TRUE(Attendre(e, texte, erreur, reussi));
	ASSERT_TRUE(reussi);
	ASSERT_TRUE(Egal(texte, "fini en retard"));
	ASSERT_FALSE(e.EnCours());
	ASSERT_GREATER(e.Images(), 0u); // des images sont passees pendant l'attente
}

TEST_CASE(NKConverse, AppelNonBloquantEchecEtAnnulation) {
	NkEnvoiAsync e;
	NkString pourquoi;
	ASSERT_FALSE(e.Lancer(nullptr, NkString("x"), pourquoi));
	ASSERT_TRUE(Contient(pourquoi, "aucun dorsal"));

	// Un dorsal qui echoue : etat « echouee », erreur rapportee.
	NkConverseBackendConserve muet;
	ASSERT_TRUE(e.Lancer(&muet, NkString("x"), pourquoi));
	NkString texte, erreur;
	bool reussi = true;
	ASSERT_TRUE(Attendre(e, texte, erreur, reussi));
	ASSERT_FALSE(reussi);
	ASSERT_TRUE(Contient(erreur, "rien a rendre"));

	// Annuler : l'appelant est libre tout de suite, le travailleur finit seul.
	NkDorsalLent lent;
	lent.millisecondes = 100;
	ASSERT_TRUE(e.Lancer(&lent, NkString("x"), pourquoi));
	e.Annuler();
	ASSERT_FALSE(e.EnCours());
	NkChrono::Sleep((int64)250); // laisse le travailleur lacher sa part avant la fin du cas

	ASSERT_TRUE(strcmp(NkEtatTacheNom(NkEtatTache::Finie), "finie") == 0);
	ASSERT_TRUE(strcmp(NkEtatTacheNom(NkEtatTache::EnCours), "en cours") == 0);
}
