// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// Banc du moteur résident TUÉ entre deux demandes (25/12/2026) : NkConverseService.h,
// NkIaMoteurCommande::GenererResident et NkAIResidentProcess::ExitedOnItsOwn.
//
// LA DEMANDE (le coordinateur, 25/12 vers 4 h 30, pour Ilyana v3 dans nos outils) : `NKIa servir` garde un moteur
// résident (NKBoltTrain --servir) ; « le moteur tué entre les deux donne une erreur nommée, sans attente infinie ».
// Le moteur est joué par CE banc relancé (NK_IA_FAUX_RESIDENT=1, le faux moteur de tests/test_service.cpp, même
// exécutable) : aucun modèle, aucune carte graphique. Le banc tue SON enfant (pid lu dans sa réponse).
//
// CONTRE-ÉPREUVE : NK_IA_MAGASIN_MUTATION=resident-tue-relance (la relance silencieuse d'avant) doit le faire rougir.
// -----------------------------------------------------------------------------
#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>
#include "NKConverse/NkConverseService.h"
#include "NKTime/NkChrono.h"

using namespace nkentseu;
using namespace nkentseu::converse;

namespace {
	bool Has(const NkString &s, const char *part) {
		return s.Find(part) != NkString::npos;
	}

	NkString Join(const NkString &a, const char *b) {
		return (NkPath(a.CStr()) / b).ToString();
	}

	void WriteText(const NkString &path, const char *text) {
		NkDirectory::CreateRecursive(NkPath(path.CStr()).GetParent().ToString().CStr());
		NkFile::WriteAllText(path.CStr(), text);
	}

	/// Le pid que le faux moteur écrit dans sa réponse (« ..., pid 1234 »), 0 s'il manque.
	uint32 PidOf(const NkString &reply) {
		const NkString::SizeType p = reply.Find("pid ");
		if (p == NkString::npos)
			return 0u;
		uint32 v = 0u;
		for (NkString::SizeType i = p + 4; i < reply.Length() && reply[i] >= '0' && reply[i] <= '9'; ++i)
			v = v * 10u + static_cast<uint32>(reply[i] - '0');
		return v;
	}
} // namespace

TEST_CASE(NKConverseResidentKilled, NamedErrorWithoutWaiting) {
#if defined(_WIN32)
	const NkString r = Join(NkDirectory::GetTempDirectory().ToString(), "nkconverse_resident_killed");
	if (NkDirectory::Exists(r.CStr()))
		NkDirectory::Delete(r.CStr(), true);
	NkDirectory::CreateRecursive(Join(r, "u").CStr());
	env::SetEnvVar("NK_IA_MODELES", Join(r, "u").CStr());
	env::SetEnvVar("NK_IA_MODELES_PLUS", Join(r, "partage").CStr());
	env::SetEnvVar("OLLAMA_MODELS", Join(r, "ollama").CStr());
	env::SetEnvVar("NK_IA_MODELE", "");
	// La base, de petits « poids » de texte, déclarée pour NOTRE moteur.
	const NkString weights = Join(r, "base.gguf");
	WriteText(weights, "base");
	NkAIModel m;
	NkAILabelName("base:e4b", m.name, m.label);
	m.format = NkString("gguf");
	m.engine = NkString("nkinfer");
	m.architecture = NkString("gemma4");
	NkAIModelFile f;
	f.role = NkString("poids");
	f.path = weights;
	m.files.PushBack(f);
	NkString err;
	ASSERT_TRUE(NkAIDeclareModel(m, Join(r, "u"), err));
	NkVector<NkAIModel> ms;
	NkAISearchModels(ms);
	const int32 b = NkAIFindModel(ms, "base:e4b");
	ASSERT_TRUE(b >= 0 && ms[static_cast<usize>(b)].full);
	// Le moteur résident : ce banc lui-même (le faux moteur répond à chaque ligne, avec son pid).
	char exe[MAX_PATH] = {};
	ASSERT_TRUE(GetModuleFileNameA(nullptr, exe, MAX_PATH) > 0);
	const NkString settings =
		NkString("moteur.nkinfer.format = questions\nmoteur.nkinfer.resident = \"") + exe + "\" --poids=\"{poids}\"\n";
	WriteText(Join(Join(r, "u"), "reglages.txt"), settings.CStr());
	NkAICommandEngine engine;
	NkAIServiceRequest d;
	d.model = NkString("base:e4b");
	NkAIServiceMessage u;
	u.role = NkString("user");
	u.content = NkString("Bonjour");
	d.messages.PushBack(u);
	NkString t1, t2, t3, t4, e3, e4;
	env::SetEnvVar("NK_IA_FAUX_RESIDENT", "1");
	// 1. Deux demandes de suite : le MÊME processus répond (le moteur reste chargé).
	const bool ok1 = engine.Generate(
		ms[static_cast<usize>(b)], d,
		[&](const NkString &t) {
			t1.Append(t);
			return true;
		},
		err);
	const bool ok2 = engine.Generate(
		ms[static_cast<usize>(b)], d,
		[&](const NkString &t) {
			t2.Append(t);
			return true;
		},
		err);
	const uint32 pid = PidOf(t1);
	// 2. Le moteur est TUÉ entre deux demandes (code 1, comme taskkill /F) : c'est NOTRE enfant, son pid est le sien.
	bool killed = false;
	if (pid != 0u && pid == PidOf(t2)) {
		HANDLE h = OpenProcess(PROCESS_TERMINATE | SYNCHRONIZE, FALSE, static_cast<DWORD>(pid));
		if (h) {
			killed = TerminateProcess(h, 1) != 0 && WaitForSingleObject(h, 5000) == WAIT_OBJECT_0;
			CloseHandle(h);
		}
	}
	// 3. La demande suivante : une erreur NOMMÉE, tout de suite (ni attente, ni relance silencieuse).
	NkChrono clock;
	const bool ok3 = engine.Generate(
		ms[static_cast<usize>(b)], d,
		[&](const NkString &t) {
			t3.Append(t);
			return true;
		},
		e3);
	const float64 seconds3 = clock.Elapsed().ToSeconds();
	// 4. Celle d'après : relancé, un NOUVEAU processus répond.
	const bool ok4 = engine.Generate(
		ms[static_cast<usize>(b)], d,
		[&](const NkString &t) {
			t4.Append(t);
			return true;
		},
		e4);
	const uint32 launches = engine.Process().Lancements();
	env::SetEnvVar("NK_IA_FAUX_RESIDENT", "");
	ASSERT_TRUE(ok1 && Has(t1, "demande 1,"));
	ASSERT_TRUE(ok2 && Has(t2, "demande 2,"));
	ASSERT_TRUE(killed);
	ASSERT_FALSE(ok3);
	ASSERT_TRUE(t3.Empty());
	ASSERT_TRUE(Has(e3, "s'est arrêté (code 1)") && Has(e3, "nkinfer") && Has(e3, "relancé à la prochaine demande"));
	ASSERT_TRUE(seconds3 < 5.0);
	ASSERT_TRUE(ok4 && Has(t4, "demande 1,"));
	ASSERT_TRUE(launches == 2u && PidOf(t4) != pid);
	// 5. (05:10) Tué PENDANT la demande (un moteur qui tenait la carte finit lentement : vu au banc réel de 05:02) :
	//    le faux moteur « 3 » meurt à sa deuxième demande avec le code 1, sans répondre. Même erreur nommée, pas de
	//    relance silencieuse ; la demande suivante relance. (« 2 », code 0 = --inactif, garde sa relance : 6 ter.)
	NkAICommandEngine engine2;
	NkString u1, u2, u3, f2;
	env::SetEnvVar("NK_IA_FAUX_RESIDENT", "3");
	const bool v1 = engine2.Generate(
		ms[static_cast<usize>(b)], d,
		[&](const NkString &t) {
			u1.Append(t);
			return true;
		},
		err);
	const bool v2 = engine2.Generate(
		ms[static_cast<usize>(b)], d,
		[&](const NkString &t) {
			u2.Append(t);
			return true;
		},
		f2);
	const bool v3 = engine2.Generate(
		ms[static_cast<usize>(b)], d,
		[&](const NkString &t) {
			u3.Append(t);
			return true;
		},
		err);
	env::SetEnvVar("NK_IA_FAUX_RESIDENT", "");
	ASSERT_TRUE(v1 && Has(u1, "demande 1,"));
	ASSERT_FALSE(v2);
	ASSERT_TRUE(Has(f2, "s'est arrêté (code 1) pendant la demande") && u2.Empty());
	ASSERT_TRUE(v3 && Has(u3, "demande 1,") && engine2.Process().Lancements() == 2u);
	env::SetEnvVar("NK_IA_MODELES", "");
	env::SetEnvVar("NK_IA_MODELES_PLUS", "");
	env::SetEnvVar("OLLAMA_MODELS", "");
	NkDirectory::Delete(r.CStr(), true);
#endif
}
