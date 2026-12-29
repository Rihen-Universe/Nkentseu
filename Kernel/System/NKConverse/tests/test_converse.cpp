// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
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
	bool Equals(const NkString &s, const char *expected) {
		return strcmp(s.Data() ? s.Data() : "", expected) == 0;
	}

	bool Contains(const NkString &s, const char *chunk) {
		return strstr(s.Data() ? s.Data() : "", chunk) != nullptr;
	}

	void Clean(const char *path) {
		if (NkFile::Exists(path))
			NkFile::Delete(path);
	}

	NkConverseRequest Request(const char *prompt, const char *catalog, const char *doc, const char *request) {
		NkConverseRequest r;
		r.prompt = NkString(prompt);
		r.catalog = NkString(catalog);
		r.currentDoc = NkString(doc);
		r.request = NkString(request);
		return r;
	}
} // namespace

// ── Requete et reponse : les valeurs par defaut disent « rien n'a eu lieu » ─────────────
TEST_CASE(NKConverse, DefaultRequestAndResponse) {
	NkConverseRequest r;
	ASSERT_EQUAL(0, (int)r.prompt.Length());
	ASSERT_EQUAL(0, (int)r.request.Length());
	NkConverseReply resp;
	ASSERT_FALSE(resp.success);
	ASSERT_EQUAL(0, (int)resp.text.Length());
}

// ── Le dorsal en conserve : il rend ce qu'on a pose, et compte ses appels ───────────────
TEST_CASE(NKConverse, CannedBackend) {
	NkConverseBackendCanned d;
	d.canned = NkString("bonjour");
	NkConverseRequest r;
	NkConverseReply resp;
	ASSERT_TRUE(d.IsAvailable());
	ASSERT_TRUE(d.Complete(r, resp));
	ASSERT_TRUE(resp.success);
	ASSERT_TRUE(Equals(resp.text, "bonjour"));
	ASSERT_EQUAL(1, (int)d.calls);
	ASSERT_TRUE(strcmp(d.Name(), "conserve") == 0);

	// Rien de pose : un refus NOMME, pas un succes vide.
	NkConverseBackendCanned empty;
	NkConverseReply resp2;
	ASSERT_FALSE(empty.Complete(r, resp2));
	ASSERT_FALSE(resp2.success);
	ASSERT_TRUE(Contains(resp2.error, "rien a rendre"));

	// Indisponible : refuse meme avec une reponse posee.
	NkConverseBackendCanned off;
	off.canned = NkString("x");
	off.available = false;
	NkConverseReply resp3;
	ASSERT_FALSE(off.IsAvailable());
	ASSERT_FALSE(off.Complete(r, resp3));
}

// ── Le dorsal fichier : il ecrit l'invite complete et relit la reponse ──────────────────
TEST_CASE(NKConverse, FileBackend) {
	NkConverseBackendFile d;
	d.promptPath = NkString("nkconverse_test_fichier_invite.txt");
	d.replyPath = NkString("nkconverse_test_fichier_reponse.txt");
	Clean(d.promptPath.Data());
	Clean(d.replyPath.Data());

	const NkConverseRequest r = Request("FORMAT", "CATALOGUE", "DOCUMENT", "FAIS-MOI UN BOUTON");

	// 1. Pas de fichier de reponse : refus nomme, mais l'invite est ecrite.
	NkConverseReply resp;
	ASSERT_FALSE(d.Complete(r, resp));
	ASSERT_TRUE(Contains(resp.error, "nkconverse_test_fichier_reponse.txt"));
	ASSERT_TRUE(NkFile::Exists(d.promptPath.Data()));
	const NkString written = NkFile::ReadAllText(d.promptPath.Data());
	ASSERT_TRUE(Contains(written, "FORMAT"));
	ASSERT_TRUE(Contains(written, "--- composants declares ---"));
	ASSERT_TRUE(Contains(written, "CATALOGUE"));
	ASSERT_TRUE(Contains(written, "--- document courant ---"));
	ASSERT_TRUE(Contains(written, "DOCUMENT"));
	ASSERT_TRUE(Contains(written, "FAIS-MOI UN BOUTON"));
	// L'invite memorisee est celle qui est partie, octet pour octet.
	ASSERT_TRUE(Equals(d.LastPrompt(), written.Data()));

	// 2. La reponse est posee : elle est relue telle quelle.
	NkFile::WriteAllText(d.replyPath.Data(), "REPONSE DU MODELE");
	NkConverseReply resp2;
	ASSERT_TRUE(d.Complete(r, resp2));
	ASSERT_TRUE(resp2.success);
	ASSERT_TRUE(Equals(resp2.text, "REPONSE DU MODELE"));

	// 3. Fichier de reponse vide : refus, pas un succes.
	NkFile::WriteAllText(d.replyPath.Data(), "");
	NkConverseReply resp3;
	ASSERT_FALSE(d.Complete(r, resp3));
	ASSERT_TRUE(Contains(resp3.error, "vide"));

	ASSERT_TRUE(d.IsAvailable());
	ASSERT_TRUE(strcmp(d.Name(), "fichier") == 0);
	Clean(d.promptPath.Data());
	Clean(d.replyPath.Data());
}

// ── L'assemblage de la requete (dorsal processus) : sections et ordre ───────────────────
TEST_CASE(NKConverse, RequestAssembly) {
	NkString full;
	NkConverseBackendProcess::WriteRequest(Request("P", "C", "D", "Q"), full);
	const char *s = full.Data();
	const char *pc = strstr(s, "--- composants declares ---");
	const char *pd = strstr(s, "--- document courant ---");
	const char *pq = strstr(s, "--- ce que je te demande maintenant ---");
	ASSERT_TRUE(pc != nullptr && pd != nullptr && pq != nullptr);
	// La demande vient EN DERNIER, apres le document (mesure du 20/09 citee dans l'en-tete).
	ASSERT_TRUE(pc < pd);
	ASSERT_TRUE(pd < pq);

	// Sections vides : elles ne sont pas ecrites.
	NkString shortText;
	NkConverseBackendProcess::WriteRequest(Request("P", "", "", ""), shortText);
	ASSERT_TRUE(Equals(shortText, "P"));
}

TEST_CASE(NKConverse, FillEveryOccurrence) {
	NkString s("{a} et {a} et {b}");
	NkConverseBackendProcess::Fill(s, "{a}", "X");
	ASSERT_TRUE(Equals(s, "X et X et {b}"));
}

// ── Le dorsal processus : un vrai processus local (copie de fichier) ────────────────────
TEST_CASE(NKConverse, ProcessBackend) {
	NkConverseBackendProcess d;
	d.name = NkString("copie-locale");
	d.promptPath = NkString("nkconverse_test_proc_invite.txt");
	d.outputPath = NkString("nkconverse_test_proc_sortie.txt");
	Clean(d.promptPath.Data());
	Clean(d.outputPath.Data());
	const NkConverseRequest r = Request("PROMPT-PROC", "", "", "");

	// 1. Sans gabarit : refus nomme, indisponible.
	NkConverseReply nothing;
	ASSERT_FALSE(d.IsAvailable());
	ASSERT_FALSE(d.Complete(r, nothing));
	ASSERT_TRUE(Contains(nothing.error, "REFUS"));

	// 2. Le « modele » est une copie : la sortie est l'invite.
#if defined(_WIN32)
	d.commandTemplate = NkString("cmd /c copy /Y {invite} {sortie}");
#else
	d.commandTemplate = NkString("cp {invite} {sortie}");
#endif
	ASSERT_TRUE(d.IsAvailable());
	NkConverseReply resp;
	ASSERT_TRUE(d.Complete(r, resp));
	ASSERT_TRUE(resp.success);
	ASSERT_EQUAL(0, (int)d.lastCode);
	ASSERT_TRUE(Contains(resp.text, "PROMPT-PROC"));
	ASSERT_TRUE(Equals(d.LastPrompt(), "PROMPT-PROC"));
	ASSERT_TRUE(strcmp(d.Name(), "copie-locale") == 0);

	// 3. Un processus qui n'ecrit rien : la sortie d'un lancement precedent ne doit PAS
	//    passer pour la reponse (garde « effacer la sortie avant »).
	NkFile::WriteAllText(d.outputPath.Data(), "RELIQUAT");
#if defined(_WIN32)
	d.commandTemplate = NkString("cmd /c exit 3");
#else
	d.commandTemplate = NkString("exit 3");
#endif
	NkConverseReply failure;
	ASSERT_FALSE(d.Complete(r, failure));
	ASSERT_FALSE(failure.success);
	ASSERT_TRUE(Contains(failure.error, "REFUS"));
	ASSERT_EQUAL(0, (int)failure.text.Length());

	Clean(d.promptPath.Data());
	Clean(d.outputPath.Data());
}

// ── La conversation : tours, historique, transcription, invite ──────────────────────────
TEST_CASE(NKConverse, ConversationTurns) {
	NkConverseConversation c;
	c.subject = NkString("un tableau de bord");
	ASSERT_TRUE(c.IsEmpty());
	NkConverseBackendCanned d;
	d.canned = NkString("Quel public vise-t-il ?");

	NkString error;
	ASSERT_TRUE(c.Send(&d, "Je veux un tableau de bord", error));
	ASSERT_EQUAL(2, (int)c.Count());
	ASSERT_TRUE(c.Turns()[0].speaker == NkSpeaker::NK_Speaker_Me);
	ASSERT_TRUE(c.Turns()[1].speaker == NkSpeaker::NK_Speaker_AI);
	ASSERT_TRUE(Equals(c.Turns()[1].text, "Quel public vise-t-il ?"));

	// Le second tour embarque l'historique dans l'invite envoyee.
	d.canned = NkString("Merci.");
	ASSERT_TRUE(c.Send(&d, "Les eleves", error));
	ASSERT_EQUAL(4, (int)c.Count());
	NkString prompt;
	c.BuildPrompt(prompt);
	ASSERT_TRUE(Contains(prompt, "Sujet : un tableau de bord"));
	ASSERT_TRUE(Contains(prompt, "moi> Je veux un tableau de bord"));
	ASSERT_TRUE(Contains(prompt, "ia> Quel public vise-t-il ?"));
	ASSERT_TRUE(Contains(prompt, "moi> Les eleves"));
	ASSERT_EQUAL(2, (int)d.calls);

	NkString transcribed;
	c.Transcribe(transcribed);
	ASSERT_TRUE(Contains(transcribed, "ia> Merci.\n"));

	c.Clear();
	ASSERT_TRUE(c.IsEmpty());
}

TEST_CASE(NKConverse, ConversationRefusal) {
	NkConverseConversation c;
	NkString error;
	NkConverseBackendCanned d;
	d.canned = NkString("x");

	// Invite vide : refus, aucun tour ajoute, dorsal non appele.
	ASSERT_FALSE(c.Send(&d, "", error));
	ASSERT_TRUE(Contains(error, "vide"));
	ASSERT_TRUE(c.IsEmpty());
	ASSERT_EQUAL(0, (int)d.calls);

	// Pas de dorsal : refus nomme (le tour de l'humain est gardé).
	ASSERT_FALSE(c.Send(nullptr, "bonjour", error));
	ASSERT_TRUE(Contains(error, "aucun dorsal"));
	ASSERT_EQUAL(1, (int)c.Count());

	// Dorsal qui n'a rien a rendre : l'erreur du dorsal est rapportee, pas de tour IA.
	NkConverseBackendCanned silent;
	ASSERT_FALSE(c.Send(&silent, "encore", error));
	ASSERT_TRUE(Contains(error, "rien a rendre"));
	ASSERT_EQUAL(2, (int)c.Count());
	ASSERT_TRUE(c.Turns()[1].speaker == NkSpeaker::NK_Speaker_Me);
}

TEST_CASE(NKConverse, TurnEscaping) {
	NkString escaped;
	NkEscape(NkString("a\\b\nc\rd"), escaped);
	ASSERT_TRUE(Equals(escaped, "a\\\\b\\ncd"));
	NkString result;
	NkUnescape(escaped.Data(), result);
	ASSERT_TRUE(Equals(result, "a\\b\ncd"));
	ASSERT_TRUE(NkSpeakerParse("ia") == NkSpeaker::NK_Speaker_AI);
	ASSERT_TRUE(NkSpeakerParse("moi") == NkSpeaker::NK_Speaker_Me);
	ASSERT_TRUE(strcmp(NkSpeakerName(NkSpeaker::NK_Speaker_AI), "ia") == 0);
}

// ── L'appel non bloquant : lancer, voir « en cours », recolter, refuser le double lancement ──
namespace {
	// Attend la fin au plus ~5 s, par pas de 10 ms ; rend vrai si recolte.
	bool Wait(NkAsyncSend &e, NkString &text, NkString &error, bool &succeeded) {
		for (int i = 0; i < 500; ++i) {
			if (e.Harvest(text, error, succeeded))
				return true;
			NkChrono::Sleep((int64)10);
		}
		return false;
	}
} // namespace

TEST_CASE(NKConverse, NonBlockingCall) {
	NkSlowBackend slow;
	slow.milliseconds = 150;
	slow.response = NkString("fini en retard");
	NkAsyncSend e;
	NkString why;

	ASSERT_FALSE(e.InProgress());
	ASSERT_TRUE(e.Launch(&slow, NkString("invite"), why));
	ASSERT_TRUE(e.InProgress());

	// L'appelant n'est PAS gele : la reponse n'est pas la, et un second lancement est refuse.
	NkString text, error;
	bool succeeded = false;
	ASSERT_FALSE(e.Harvest(text, error, succeeded));
	ASSERT_FALSE(e.Launch(&slow, NkString("autre"), why));
	ASSERT_TRUE(Contains(why, "deja en cours"));

	ASSERT_TRUE(Wait(e, text, error, succeeded));
	ASSERT_TRUE(succeeded);
	ASSERT_TRUE(Equals(text, "fini en retard"));
	ASSERT_FALSE(e.InProgress());
	ASSERT_GREATER(e.Images(), 0u); // des images sont passees pendant l'attente
}

TEST_CASE(NKConverse, NonBlockingCallFailureAndCancel) {
	NkAsyncSend e;
	NkString why;
	ASSERT_FALSE(e.Launch(nullptr, NkString("x"), why));
	ASSERT_TRUE(Contains(why, "aucun dorsal"));

	// Un dorsal qui echoue : etat « echouee », erreur rapportee.
	NkConverseBackendCanned silent;
	ASSERT_TRUE(e.Launch(&silent, NkString("x"), why));
	NkString text, error;
	bool succeeded = true;
	ASSERT_TRUE(Wait(e, text, error, succeeded));
	ASSERT_FALSE(succeeded);
	ASSERT_TRUE(Contains(error, "rien a rendre"));

	// Annuler : l'appelant est libre tout de suite, le travailleur finit seul.
	NkSlowBackend slow;
	slow.milliseconds = 100;
	ASSERT_TRUE(e.Launch(&slow, NkString("x"), why));
	e.Cancel();
	ASSERT_FALSE(e.InProgress());
	NkChrono::Sleep((int64)250); // laisse le travailleur lacher sa part avant la fin du cas

	ASSERT_TRUE(strcmp(NkTaskStateName(NkTaskState::NK_TaskState_Finished), "finie") == 0);
	ASSERT_TRUE(strcmp(NkTaskStateName(NkTaskState::NK_TaskState_In_Progress), "en cours") == 0);
}
