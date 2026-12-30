/**
 * @file test_cloud_tool.cpp
 * @brief Banc des grands nuages SANS CLÉ par leur outil officiel (NkConverseCloudTool.h) : le jeton court de « az » et
 *        de « gcloud », puis son envoi en « Authorization: Bearer » à un faux service sur 127.0.0.1.
 * @details Aucun vrai outil, aucun vrai compte, aucun appel payant : « az » et « gcloud » sont de FAUX outils (des
 *          scripts écrits par ce banc, désignés par NK_AZ et NK_GCLOUD) qui ne rendent un jeton factice QUE pour la
 *          commande exacte de la page officielle (relevé du 30/12/2026) ; le service est le faux serveur de NKConverse
 *          (NkFakeAIServer), qui exige ce jeton.
 *          CONTRE-ÉPREUVES (NK_BANC_NUAGE_MUTATION, posée avant de lancer le banc) : « portee-ancienne » doit rougir
 *          AzureToken et BearerRoundTrip ; « gcloud-adc » doit rougir GoogleToken.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>
#include "NKConverse/NkConverseCloudTool.h"
#include "NKConverse/NkConverseFakeServer.h"
#include "NKConverse/NkConverseProviders.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkPath.h"

using namespace nkentseu;
using namespace nkentseu::converse;

// Les faux outils sont des scripts de Windows (« az.cmd », « gcloud.cmd ») : ailleurs, ce banc ne compile rien.
#if defined(_WIN32)
namespace {
	/// Le jeton factice de chaque faux outil (16 caractères au moins, sans blanc : l'allure d'un jeton).
	const char *const kAzureToken = "eyJ0eXAiOiJKV1QiFAUXJETONAZURE.banc.az";
	const char *const kGoogleToken = "ya29.FAUXJETONGOOGLE.banc.gcloud";

	bool Has(const NkString &s, const char *part) {
		return s.Find(part) != NkString::npos;
	}

	NkString Join(const NkString &a, const char *b) {
		return (NkPath(a.CStr()) / b).ToString();
	}

	/// Le dossier du banc, vidé : un sous-dossier par faux outil (son marqueur « deconnecte » lui est propre).
	NkString Folder() {
		const NkString r = Join(NkDirectory::GetTempDirectory().ToString(), "nkconverse_cloud_tool");
		return r;
	}

	/// Le lanceur du banc : la ligne de commande, sa sortie (et ses erreurs) au fil de l'eau, son code. Les
	/// applications posent le leur (NkProcessWithInput du kit) ; celui-ci passe par le transport de NKConverse.
	bool BenchLauncher(const NkString &command, const char *input, usize n, NkString &output, int32 &code) {
		(void)input;
		(void)n;
		output.Clear();
		bool cut = false;
		return transportdetail::LaunchStreaming(
			command,
			[&output](const char *b, uint32 k) {
				output.Append(b, k);
				return true;
			},
			code, cut);
	}

	/// Écrit les deux faux outils et pose NK_AZ, NK_GCLOUD et le lanceur du banc. Rend le dossier du banc.
	NkString Prepare() {
		const NkString r = Folder();
		if (NkDirectory::Exists(r.CStr()))
			NkDirectory::Delete(r.CStr(), true);
		NkDirectory::CreateRecursive(Join(r, "az").CStr());
		NkDirectory::CreateRecursive(Join(r, "gcloud").CStr());
		// « az » : un jeton factice pour la commande EXACTE de la page officielle, sinon un refus (code 2) ; avec le
		// marqueur « deconnecte », le message du vrai outil quand personne n'est connecté (code 1). Chaque appel est
		// noté (ses arguments seulement : ils ne contiennent aucun secret).
		const NkString az = NkString("@echo off\r\n") + ">>\"%~dp0appels.txt\" echo %*\r\n" +
							"if exist \"%~dp0deconnecte\" goto deconnecte\r\n" +
							"if \"%~1\"==\"account\" if \"%~2\"==\"get-access-token\" if \"%~3\"==\"--resource\" " +
							"if \"%~4\"==\"https://ai.azure.com\" if \"%~5\"==\"--query\" if \"%~6\"==\"accessToken\" " +
							"if \"%~7\"==\"-o\" if \"%~8\"==\"tsv\" if \"%~9\"==\"\" goto jeton\r\n" +
							"echo ERROR: unrecognized arguments: %* 1>&2\r\nexit /b 2\r\n" + ":deconnecte\r\n" +
							"echo ERROR: Please run 'az login' to setup account. 1>&2\r\nexit /b 1\r\n" + ":jeton\r\n" +
							"echo " + kAzureToken + "\r\nexit /b 0\r\n";
		const NkString gcloud = NkString("@echo off\r\n") + ">>\"%~dp0appels.txt\" echo %*\r\n" +
								"if exist \"%~dp0deconnecte\" goto deconnecte\r\n" +
								"if \"%~1\"==\"auth\" if \"%~2\"==\"print-access-token\" if \"%~3\"==\"\" goto jeton\r\n" +
								"echo ERROR: (gcloud) Invalid choice: %* 1>&2\r\nexit /b 2\r\n" + ":deconnecte\r\n" +
								"echo ERROR: (gcloud.auth.print-access-token) You do not currently have an active "
								"account selected. 1>&2\r\nexit /b 1\r\n" +
								":jeton\r\n" + "echo " + kGoogleToken + "\r\nexit /b 0\r\n";
		const NkString azPath = Join(Join(r, "az"), "az.cmd");
		const NkString gcloudPath = Join(Join(r, "gcloud"), "gcloud.cmd");
		NkFile::WriteAllText(azPath.CStr(), az.CStr());
		NkFile::WriteAllText(gcloudPath.CStr(), gcloud.CStr());
		env::SetEnvVar("NK_AZ", azPath.CStr());
		env::SetEnvVar("NK_GCLOUD", gcloudPath.CStr());
		NkConverseSetLauncher(&BenchLauncher);
		return r;
	}

	/// Ce que le faux outil a reçu, appel par appel (une ligne chacun).
	NkString Calls(const NkString &r, const char *tool) {
		const NkString f = Join(Join(r, tool), "appels.txt");
		return NkFile::Exists(f.CStr()) ? NkFile::ReadAllText(f.CStr()) : NkString();
	}

	void Finish(const NkString &r) {
		env::SetEnvVar("NK_AZ", "");
		env::SetEnvVar("NK_GCLOUD", "");
		NkConverseSetLauncher(nullptr);
		if (NkDirectory::Exists(r.CStr()))
			NkDirectory::Delete(r.CStr(), true);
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
} // namespace

// ── 1. « az » connecté : le jeton court, par la commande exacte de la page (ressource https://ai.azure.com) ─────────
TEST_CASE(NKConverseCloudTool, AzureToken) {
	const NkString r = Prepare();
	NkString token, why;
	const uint8 e = NkCloudToolToken(NkString("az"), token, why);
	const NkString calls = Calls(r, "az");
	ASSERT_TRUE(e == 0u);
	ASSERT_TRUE(token == kAzureToken);
	ASSERT_TRUE(Has(calls, "account get-access-token --resource https://ai.azure.com --query accessToken -o tsv"));
	antdetail::Clear(token);
	Finish(r);
}

// ── 2. « gcloud » connecté : le jeton court de « gcloud auth print-access-token » ──────────────────────────────────
TEST_CASE(NKConverseCloudTool, GoogleToken) {
	const NkString r = Prepare();
	NkString token, why;
	const uint8 e = NkCloudToolToken(NkString("gcloud"), token, why);
	ASSERT_TRUE(e == 0u);
	ASSERT_TRUE(token == kGoogleToken);
	ASSERT_TRUE(Has(Calls(r, "gcloud"), "auth print-access-token"));
	antdetail::Clear(token);
	Finish(r);
}

// ── 3. Personne n'est connecté : « pas connecté », le message de l'outil et la commande à taper, aucun jeton ─────────
TEST_CASE(NKConverseCloudTool, NotConnected) {
	const NkString r = Prepare();
	NkFile::WriteAllText(Join(Join(r, "az"), "deconnecte").CStr(), "1");
	NkFile::WriteAllText(Join(Join(r, "gcloud"), "deconnecte").CStr(), "1");
	NkString token, why, token2, why2;
	const uint8 e = NkCloudToolToken(NkString("az"), token, why);
	const uint8 e2 = NkCloudToolToken(NkString("gcloud"), token2, why2);
	ASSERT_TRUE(e == 1u && token.Empty());
	ASSERT_TRUE(Has(why, "Please run 'az login'") && Has(why, "« az login »"));
	ASSERT_TRUE(e2 == 1u && token2.Empty());
	ASSERT_TRUE(Has(why2, "active account") && Has(why2, "« gcloud auth login »"));
	Finish(r);
}

// ── 4. L'outil manque, le lanceur manque, l'outil est inconnu : chaque cas est DIT, rien n'est lancé ──────────────────
TEST_CASE(NKConverseCloudTool, MissingCases) {
	const NkString r = Prepare();
	NkString token, why;
	env::SetEnvVar("NK_AZ", Join(r, "absent.cmd").CStr());
	const uint8 missing = NkCloudToolToken(NkString("az"), token, why);
	ASSERT_TRUE(missing == 2u && Has(why, "NK_AZ ne désigne aucun fichier"));
	env::SetEnvVar("NK_AZ", Join(Join(r, "az"), "az.cmd").CStr());
	NkConverseSetLauncher(nullptr);
	NkString why2;
	const uint8 noLauncher = NkCloudToolToken(NkString("az"), token, why2);
	ASSERT_TRUE(noLauncher == 4u && Has(why2, "aucun lanceur"));
	ASSERT_TRUE(Calls(r, "az").Empty());
	NkConverseSetLauncher(&BenchLauncher);
	NkString why3;
	const uint8 unknown = NkCloudToolToken(NkString("aws"), token, why3);
	ASSERT_TRUE(unknown == 5u && token.Empty());
	ASSERT_TRUE(NkCloudToolFind(NkString("gcloud")) != nullptr &&
				NkString(NkCloudToolFind(NkString("gcloud"))->loginCommand) == "gcloud auth login");
	Finish(r);
}

// ── 5. Le jeton part en « Authorization: Bearer » (protocole d'Anthropic comme d'OpenAI), et le service l'accepte ────
TEST_CASE(NKConverseCloudTool, BearerRoundTrip) {
	const NkString r = Prepare();
	NkString token, why;
	ASSERT_TRUE(NkCloudToolToken(NkString("az"), token, why) == 0u);
	// les en-têtes : Claude sur Microsoft Foundry par Entra veut le jeton en Bearer, jamais en x-api-key
	NkProviderSettings claude;
	claude.kind = NkProviderKind::NK_ProviderKind_Anthropic;
	claude.bearerToken = true;
	NkAIHttpRequest rq;
	protocols::KeyHeaders(claude, token, rq);
	bool bearer = false, xkey = false;
	for (usize i = 0; i < rq.headers.Size(); ++i) {
		bearer = bearer || (rq.headers[i].key == "Authorization" && rq.headers[i].value == NkString("Bearer ") + token);
		xkey = xkey || rq.headers[i].key == "x-api-key";
	}
	ASSERT_TRUE(bearer && !xkey);
	// l'aller et retour : le faux service n'accepte QUE ce jeton
	NkFakeAIServer service;
	service.expectedKey = token;
	service.pauseMs = 0u;
	// le faux service ne répond qu'aux modèles qu'il annonce
	const char *names[2] = {"claude-faux", "google/gemini-faux"};
	for (int32 k = 0; k < 2; ++k) {
		NkFakeAIServer::Model m;
		m.name = NkString(names[k]);
		m.tools = false;
		service.models.PushBack(m);
	}
	ASSERT_TRUE(service.Start());
	const char *chunks[2] = {"Bonjour ", "du nuage."};
	service.PushText(chunks, 2u);
	claude.address = service.Address();
	claude.model = NkString("claude-faux");
	NkAIResponse resp;
	const bool ok = NkAIChat(claude, token, Question("Qui es-tu ?"), resp, [](const NkString &) {});
	ASSERT_TRUE(ok && resp.text == "Bonjour du nuage.");
	// le protocole d'OpenAI (Gemini sur Vertex, OpenAI sur Azure) : le jeton de « gcloud », toujours en Bearer
	NkString token2, why2;
	ASSERT_TRUE(NkCloudToolToken(NkString("gcloud"), token2, why2) == 0u);
	service.expectedKey = token2;
	const char *chunks2[1] = {"Vertex."};
	service.PushText(chunks2, 1u);
	NkProviderSettings gemini;
	gemini.kind = NkProviderKind::NK_ProviderKind_OpenAI;
	gemini.address = service.Address() + "/v1";
	gemini.model = NkString("google/gemini-faux");
	NkAIResponse resp2;
	const bool ok2 = NkAIChat(gemini, token2, Question("Et toi ?"), resp2, [](const NkString &) {});
	ASSERT_TRUE(ok2 && resp2.text == "Vertex.");
	// un mauvais jeton est refusé : le faux service juge vraiment
	NkAIResponse resp3;
	const char *chunks3[1] = {"jamais."};
	service.PushText(chunks3, 1u);
	const bool ok3 = NkAIChat(gemini, NkString("mauvais-jeton-du-banc"), Question("Et toi ?"), resp3,
							  [](const NkString &) {});
	ASSERT_FALSE(ok3);
	service.Stop();
	antdetail::Clear(token);
	antdetail::Clear(token2);
	Finish(r);
}

// ── 6. LE TRANSPORT demande lui-même le jeton (réglage cloudTool, aucune clé passée) : envoi et liste des modèles ────
TEST_CASE(NKConverseCloudTool, TransportAsksTool) {
	const NkString r = Prepare();
	NkFakeAIServer service;
	service.expectedKey = NkString(kGoogleToken);
	service.pauseMs = 0u;
	NkFakeAIServer::Model m;
	m.name = NkString("google/gemini-faux");
	m.tools = false;
	service.models.PushBack(m);
	ASSERT_TRUE(service.Start());
	const char *chunks[1] = {"Sans clé."};
	service.PushText(chunks, 1u);
	NkProviderSettings gemini;
	gemini.kind = NkProviderKind::NK_ProviderKind_OpenAI;
	gemini.address = service.Address() + "/v1";
	gemini.model = NkString("google/gemini-faux");
	gemini.cloudTool = NkString("gcloud");
	NkAIResponse resp;
	const bool ok = NkAIChat(gemini, NkString(), Question("Bonjour ?"), resp, [](const NkString &) {});
	ASSERT_TRUE(ok && resp.text == "Sans clé.");
	// la liste des modèles passe par le même jeton
	NkVector<NkConverseModelInfo> models;
	NkString pattern;
	const NkAIDiagnosis d = NkAIListModels(gemini, NkString(), models, pattern);
	ASSERT_TRUE(d == NkAIDiagnosis::NK_AIDiagnosis_OK && models.Size() == 1u);
	// l'outil n'est plus connecté : rien ne part, la raison dit la commande à taper
	NkFile::WriteAllText(Join(Join(r, "gcloud"), "deconnecte").CStr(), "1");
	NkAIResponse resp2;
	const bool ok2 = NkAIChat(gemini, NkString(), Question("Bonjour ?"), resp2, [](const NkString &) {});
	ASSERT_FALSE(ok2);
	ASSERT_TRUE(resp2.diag == NkAIDiagnosis::NK_AIDiagnosis_No_Key && Has(resp2.error, "« gcloud auth login »"));
	service.Stop();
	Finish(r);
}
#endif
