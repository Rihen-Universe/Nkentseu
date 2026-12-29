// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// =============================================================================
// test_ordonnanceur_after : After<X> explicite contre l'arête implicite des conflits d'accès, et le vrai cycle.
//
// Le défaut (trouvé en compilant la page NkSystem) : NkScheduler::RebuildDAG ajoute une arête implicite pour deux
// systèmes qui se disputent un composant dans le même groupe (le premier enregistré passe d'abord). Quand l'un d'eux
// déclare After<l'autre> et qu'il a été enregistré le premier, les deux arêtes se contredisent : RunGroup voit un
// cycle et abandonne le groupe SANS RIEN DIRE ; aucun système ne tourne.
//
// Décision de Rodolf (26/12/2026) : l'arête explicite l'emporte ; un vrai cycle (A après B et B après A) écrit une
// erreur au journal au lieu de se taire.
//
// Usage : test_ordonnanceur_after <cas> (un cas par processus), cas = 1 à 4 :
//   1  Movement (qui lit Velocity, After<Input>) enregistré AVANT Input (qui écrit Velocity) : ordre Input, Movement ;
//   2  enregistrés dans l'ordre naturel (Input d'abord) : même ordre (le cas qui marchait déjà) ;
//   3  vrai cycle (A après B, B après A) : aucun des deux ne tourne ET une erreur est journalisée ;
//   4  contre-épreuve : deux systèmes sans lien tournent tous les deux, et aucune erreur n'est journalisée.
// Critères annoncés AVANT la mesure : cas 1 ROUGE (rien ne tourne) et cas 3 ROUGE (rien n'est journalisé) sur le code
// d'avant ; cas 2 et 4 verts des deux côtés ; tout vert après la correction.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

#include "NKLogger/NkRegistry.h" // avant tout en-tête qui tire NkLog.h : la macro logger renomme tout mot « logger » qui suit
#include "NKLogger/NkLog.h"
#include "NKECS/World/NkWorld.h"
#include "NKECS/System/NkSystem.h"
#include "NKECS/System/NkScheduler.h"
#include "NKLogger/Sinks/NkConsoleSink.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::ecs;

struct Velocity {
		float32 vx = 0.f;
};

struct Transform {
		float32 x = 0.f;
};

static const char *g_order[8];
static uint32 g_count = 0;

static void Record(const char *name) {
	if (g_count < 8) {
		g_order[g_count++] = name;
	}
}

class InputSystem : public NkSystem {
	public:
		NkSystemDesc Describe() const override {
			return NkSystemDesc{}.Writes<Velocity>().Named("Input");
		}

		void Execute(NkWorld &, float32) override {
			Record("Input");
		}
};

class MovementSystem : public NkSystem {
	public:
		NkSystemDesc Describe() const override {
			return NkSystemDesc{}.Writes<Transform>().Reads<Velocity>().After<InputSystem>().Named("Movement");
		}

		void Execute(NkWorld &, float32) override {
			Record("Movement");
		}
};

class UnlinkedA : public NkSystem {
	public:
		NkSystemDesc Describe() const override {
			return NkSystemDesc{}.Named("A");
		}

		void Execute(NkWorld &, float32) override {
			Record("A");
		}
};

class UnlinkedB : public NkSystem {
	public:
		NkSystemDesc Describe() const override {
			return NkSystemDesc{}.Named("B");
		}

		void Execute(NkWorld &, float32) override {
			Record("B");
		}
};
class CycleB;

class CycleA : public NkSystem {
	public:
		NkSystemDesc Describe() const override {
			return NkSystemDesc{}.After<CycleB>().Named("CycleA");
		}

		void Execute(NkWorld &, float32) override {
			Record("CycleA");
		}
};

class CycleB : public NkSystem {
	public:
		NkSystemDesc Describe() const override {
			return NkSystemDesc{}.After<CycleA>().Named("CycleB");
		}

		void Execute(NkWorld &, float32) override {
			Record("CycleB");
		}
};

// Un sink qui compte les messages d'erreur.
class PuitDErreurs : public NkISink {
	public:
		PuitDErreurs() : mFormateur(memory::NkMakeUnique<NkLoggerFormatter>("%v")) {
		}

		void Log(const NkLogMessage &message) override {
			if (message.level >= NkLogLevel::NK_LogLevel_Error) {
				++erreurs;
			}
		}

		void Flush() override {
		}

		void SetFormatter(memory::NkUniquePtr<NkLoggerFormatter> formateur) override {
			mFormateur = traits::NkMove(formateur);
		}

		void SetPattern(const NkString &pattern) override {
			mFormateur->SetPattern(pattern);
		}

		NkLoggerFormatter *GetFormatter() const override {
			return mFormateur.Get();
		}

		NkString GetPattern() const override {
			return mFormateur->GetPattern();
		}

		uint32 erreurs = 0;

	private:
		memory::NkUniquePtr<NkLoggerFormatter> mFormateur;
};

template <typename A, typename B> static void Lancer(NkScheduler &s) {
	s.AddSystem<A>();
	s.AddSystem<B>();
}

int main(int argc, char **argv) {
	const int32 cas = argc > 1 ? (argv[1][0] - '0') : 0;
	auto puit = memory::NkMakeShared<PuitDErreurs>();
	NkLog::Instance().ClearSinks();
	NkLog::Instance().AddSink(puit);
	NkLog::Instance().SetLevel(NkLogLevel::NK_LogLevel_Debug);

	NkWorld *monde = new NkWorld();
	NkScheduler *s = new NkScheduler(1);
	bool ok = false;
	if (cas == 1) {
		Lancer<MovementSystem, InputSystem>(*s); // le mouvement d'abord, l'entrée ensuite
	} else if (cas == 2) {
		Lancer<InputSystem, MovementSystem>(*s);
	} else if (cas == 3) {
		Lancer<CycleA, CycleB>(*s);
	} else if (cas == 4) {
		Lancer<UnlinkedA, UnlinkedB>(*s);
	}
	s->Init(*monde);
	s->Run(*monde, 0.016f);
	s->Shutdown(*monde);

	if (cas == 1 || cas == 2) {
		ok = (g_count == 2 && g_order[0][0] == 'I' && g_order[1][0] == 'M');
	} else if (cas == 3) {
		ok = (g_count == 0 && puit->erreurs >= 1);
	} else if (cas == 4) {
		ok = (g_count == 2 && puit->erreurs == 0);
	}
	NkPrintln("cas {} : exécutés {}, erreurs journalisées {} : {}", cas, g_count, puit->erreurs, ok ? "OK" : "ECHEC");
	delete s;
	delete monde;
	return ok ? 0 : 1;
}
