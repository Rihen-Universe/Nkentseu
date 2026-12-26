// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemples compilés de la page a_compiler/NkSystem.md : un système de déplacement, l'ordre imposé par After, un
// système fait d'une lambda (AddLambda) et Excludes (une donnée, qui ne filtre rien toute seule).
// Complète systemes.cpp (qui montre l'ordonnanceur par groupes). Sortie comparée à ecs_systemes_ordre.attendu.

#include "NKECS/World/NkWorld.h"
#include "NKECS/System/NkSystem.h"
#include "NKECS/System/NkScheduler.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::ecs;

struct Transform {
	float32 x = 0.f, y = 0.f, z = 0.f;
};
struct Velocity {
	float32 vx = 0.f, vy = 0.f, vz = 0.f;
};
struct Health {
	float32 value = 0.f;
};
struct Dead {};

// Le journal de l'ordre dans lequel les systèmes s'exécutent.
static const char *g_ordre[8];
static uint32 g_nombre = 0;
static void Noter(const char *nom) {
	if (g_nombre < 8) {
		g_ordre[g_nombre++] = nom;
	}
}
static void AfficherOrdre(const char *titre) {
	NkPrintln("{} :", titre);
	for (uint32 i = 0; i < g_nombre; ++i) {
		NkPrintln("  {}. {}", i + 1, g_ordre[i]);
	}
	g_nombre = 0;
}

// ── Exemple 1 : un système de déplacement ──
class MovementSystem : public NkSystem {
	public:
		NkSystemDesc Describe() const override {
			return NkSystemDesc{}
				.Writes<Transform>() // écrit Transform (lecture implicite)
				.Reads<Velocity>()	 // lit Velocity seulement
				.InGroup(NkSystemGroup::NK_SystemGroup_Update)
				.Named("MovementSystem");
		}
		void Execute(NkWorld &world, float32 dt) override {
			Noter("MovementSystem");
			world.Query<Transform, const Velocity>().ForEach([dt](NkEntityId, Transform &t, const Velocity &v) {
				t.x += v.vx * dt;
				t.y += v.vy * dt;
				t.z += v.vz * dt;
			});
		}
};

// ── Exemple 2 : l'entrée, qui doit tourner AVANT le mouvement ──
class InputSystem : public NkSystem {
	public:
		NkSystemDesc Describe() const override {
			return NkSystemDesc{}.Writes<Velocity>().InGroup(NkSystemGroup::NK_SystemGroup_Update).Named("InputSystem");
		}
		void Execute(NkWorld &world, float32) override {
			Noter("InputSystem");
			world.Query<Velocity>().ForEach([](NkEntityId, Velocity &v) { v.vx = 2.f; });
		}
};
class MovementApresEntree : public NkSystem {
	public:
		NkSystemDesc Describe() const override {
			return NkSystemDesc{}
				.Writes<Transform>()
				.Reads<Velocity>()
				.After<InputSystem>() // garantit l'ordre InputSystem puis ce système
				.InGroup(NkSystemGroup::NK_SystemGroup_Update)
				.Named("MovementApresEntree");
		}
		void Execute(NkWorld &world, float32 dt) override {
			Noter("MovementApresEntree");
			world.Query<Transform, const Velocity>().ForEach(
				[dt](NkEntityId, Transform &t, const Velocity &v) { t.x += v.vx * dt; });
		}
};

// ── Exemple 4 : Excludes est une donnée du système ; c'est Without qui filtre ──
class HealthSystem : public NkSystem {
	public:
		NkSystemDesc Describe() const override {
			return NkSystemDesc{}.Writes<Health>().Excludes<Dead>().Named("HealthSystem");
		}
		void Execute(NkWorld &world, float32) override {
			traites = 0;
			world.Query<Health>().Without<Dead>().ForEach([this](NkEntityId, Health &h) {
				h.value -= 1.f;
				++traites;
			});
			tousTraites = 0;
			world.Query<Health>().ForEach([this](NkEntityId, Health &) { ++tousTraites; });
		}
		uint32 traites = 0, tousTraites = 0;
};

int main() {
	// ── Exemple 1 ──
	NkWorld *monde = new NkWorld();
	const NkEntityId e = monde->Create().With<Transform>().With<Velocity>({1.f, 0.f, 0.f}).Build();
	NkScheduler *s1 = new NkScheduler(1);
	s1->AddSystem<MovementSystem>();
	s1->Init(*monde);
	s1->Run(*monde, 0.5f);
	NkPrintln("après une image de 0,5 s : x = {}", monde->Get<Transform>(e)->x);
	AfficherOrdre("ordre d'exécution");
	s1->Shutdown(*monde);
	delete s1;

	// ── Exemple 2 : After impose l'ordre ──
	// Ici l'entrée est enregistrée AVANT le mouvement, comme dans la page : InputSystem puis MovementApresEntree.
	NkScheduler *s2 = new NkScheduler(1);
	s2->AddSystem<InputSystem>();
	s2->AddSystem<MovementApresEntree>();
	s2->Init(*monde);
	s2->Run(*monde, 1.f);
	AfficherOrdre("avec After<InputSystem>, entrée enregistrée d'abord");
	s2->Shutdown(*monde);
	delete s2;
	// Enregistrés dans l'ordre inverse, ils tournent dans le même ordre : l'ordre explicite After l'emporte sur
	// l'ordre d'enregistrement des conflits d'accès (corrigé le 26/12/2026 : avant, les deux se contredisaient, le
	// groupe était abandonné en silence et aucun système ne tournait ; voir tests/test_ordonnanceur_after.cpp).
	NkScheduler *s2b = new NkScheduler(1);
	s2b->AddSystem<MovementApresEntree>();
	s2b->AddSystem<InputSystem>();
	s2b->Init(*monde);
	s2b->Run(*monde, 1.f);
	AfficherOrdre("After<InputSystem>, mouvement enregistré avant l'entrée");
	s2b->Shutdown(*monde);
	delete s2b;

	// ── Exemple 3 : un système lambda, sans classe ──
	NkScheduler *s3 = new NkScheduler(1);
	s3->AddLambda(NkSystemDesc{}.Writes<Transform>().InGroup(NkSystemGroup::NK_SystemGroup_Update).Named("LambdaGravity"),
				  [](NkWorld &w, float32 dt) {
					  w.Query<Transform>().ForEach([dt](NkEntityId, Transform &t) { t.y -= 9.81f * dt; });
				  });
	s3->Init(*monde);
	const float32 yAvant = monde->Get<Transform>(e)->y;
	s3->Run(*monde, 0.5f);
	NkPrintln("la gravité a fait baisser y de {}", yAvant - monde->Get<Transform>(e)->y);
	NkPrintln("nom du système lambda : {}", s3->GetSystemName(0));
	s3->Shutdown(*monde);
	delete s3;

	// ── Exemple 4 : Excludes ne filtre pas, Without oui ──
	(void)monde->Create().With<Health>({10.f}).Build();
	(void)monde->Create().With<Health>({10.f}).With<Dead>().Build();
	NkScheduler *s4 = new NkScheduler(1);
	HealthSystem &sante = s4->AddSystem<HealthSystem>();
	s4->Init(*monde);
	s4->Run(*monde, 1.f);
	NkPrintln("entités traitées avec Without<Dead> : {}, entités vues sans filtre : {}", sante.traites, sante.tousTraites);
	NkPrintln("Excludes<Dead> est noté dans la description : {}",
			  sante.Describe().excludeMask.Has(NkIdOf<Dead>()) ? "oui" : "non");
	s4->Shutdown(*monde);
	delete s4;
	delete monde;
	return 0;
}
