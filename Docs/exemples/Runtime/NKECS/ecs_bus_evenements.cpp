/**
 * @file ecs_bus_evenements.cpp
 * @brief Exemples compilés de la page a_compiler/NkGameplayEventBus.md : s'abonner et émettre (Emit), la file différée
 *        (Queue, Drain, Clear, HasPending), la vie des abonnés (désabonnement, abonné qui se retire lui-même), la file
 *        remplie par un autre fil, l'événement porteur d'un résultat, le canal seul (NkEventChannel) et les pièges.
 * @details Sortie comparée à ecs_bus_evenements.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKECS/Events/NkGameplayEventBus.h"
#include "NKECS/World/NkWorld.h"
#include "NKThreading/NkThread.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using nkentseu::NkPrintln;
using namespace nkentseu::ecs;
using nkentseu::threading::NkThread;

// ── Les événements de l'exemple ──
struct DamageEvent {
	NkEntityId target;
	float32 amount = 0.f;
	NkEntityId source;
};
NK_EVENT(DamageEvent)

struct QuestCompletedEvent {
	uint32 questId = 0;
};
NK_EVENT(QuestCompletedEvent)

struct NetworkMessageEvent {
	uint32 playerId = 0;
	uint32 valeur = 0;
};

// Un événement qui porte l'adresse où le handler écrit son résultat : le handler ne reçoit qu'un `const T &`,
// il ne peut pas modifier l'événement lui-même.
struct DamageCalculationEvent {
	float32 baseDamage = 0.f;
	float32 *finalDamage = nullptr;
};

struct TaggedEvent {
	uint8 priority = 0;
	uint8 category = 0;
};

// Un abonné qui se retire à sa destruction (la vie des abonnés).
class QuestManager {
	public:
		explicit QuestManager(NkGameplayEventBus &bus) : mBus(bus) {
			mSub = mBus.Subscribe<QuestCompletedEvent>([this](const QuestCompletedEvent &e) { mDerniere = e.questId; });
		}
		~QuestManager() {
			mBus.Unsubscribe<QuestCompletedEvent>(mSub);
		}
		uint32 mDerniere = 0;

	private:
		NkGameplayEventBus &mBus;
		NkGameplayEventBus::SubscriptionId mSub = 0;
};

int main() {
	const NkEntityId joueur{1, 1};
	const NkEntityId ennemi{2, 1};

	// ── Exemple 1 : s'abonner, émettre, se désabonner ──
	{
		NkGameplayEventBus bus;
		float32 total = 0.f;
		const auto sub = bus.Subscribe<DamageEvent>([&total](const DamageEvent &e) { total += e.amount; });
		bus.Emit<DamageEvent>(DamageEvent{joueur, 25.f, ennemi}); // appelé tout de suite, sur ce fil
		NkPrintln("après Emit : {} de dégâts reçus", total);
		DamageEvent lourd{joueur, 5.f, ennemi};
		bus.Emit<DamageEvent>(static_cast<DamageEvent &&>(lourd)); // la forme par déplacement
		NkPrintln("après Emit déplacé : {}", total);
		bus.Unsubscribe<DamageEvent>(sub);
		bus.Emit<DamageEvent>(DamageEvent{joueur, 100.f, ennemi});
		NkPrintln("après Unsubscribe : {} (inchangé)", total);

		// Plusieurs abonnés au même type : appelés dans l'ordre d'abonnement.
		NkGameplayEventBus bus2;
		int32 ordre = 0, a = 0, b = 0, c = 0;
		bus2.Subscribe<DamageEvent>([&](const DamageEvent &) { a = ++ordre; });
		bus2.Subscribe<DamageEvent>([&](const DamageEvent &) { b = ++ordre; });
		bus2.Subscribe<DamageEvent>([&](const DamageEvent &) { c = ++ordre; });
		bus2.Emit<DamageEvent>(DamageEvent{joueur, 1.f, ennemi});
		NkPrintln("ordre d'appel des trois abonnés : {} {} {}", a, b, c);
	}

	// ── Exemple 2 : la file différée ──
	{
		NkWorld *monde = new NkWorld();
		NkGameplayEventBus bus;
		int32 recus = 0;
		bus.Subscribe<DamageEvent>([&recus](const DamageEvent &) { ++recus; });
		const NkEntityId cible = monde->Create().Build();
		bus.Queue<DamageEvent>(DamageEvent{cible, 30.f, ennemi}); // en file : rien n'est appelé
		bus.Queue<DamageEvent>(DamageEvent{cible, 30.f, ennemi});
		NkPrintln("en file : {} reçus, en attente : {}", recus, bus.HasPending() ? "oui" : "non");
		monde->DestroyDeferred(cible); // les opérations du monde aussi se diffèrent
		monde->FlushDeferred();
		bus.Drain(); // les événements en file sont livrés ici
		NkPrintln("après Drain : {} reçus, en attente : {}", recus, bus.HasPending() ? "oui" : "non");
		// Annuler ce qui est en file.
		bus.Queue<DamageEvent>(DamageEvent{cible, 1.f, ennemi});
		bus.Clear();
		bus.Drain();
		NkPrintln("après Clear puis Drain : {} reçus (rien de plus)", recus);
		// Piège : un événement en file qu'on ne draine jamais n'est jamais traité.
		bus.Queue<DamageEvent>(DamageEvent{cible, 1.f, ennemi});
		NkPrintln("sans Drain : {} reçus, en attente : {}", recus, bus.HasPending() ? "oui" : "non");
		delete monde;
	}

	// ── Exemple 3 : la vie des abonnés ──
	{
		NkGameplayEventBus bus;
		{
			QuestManager manager(bus);
			bus.Emit<QuestCompletedEvent>(QuestCompletedEvent{42});
			NkPrintln("le manager a vu la quête {}", manager.mDerniere);
		} // détruit : il se désabonne
		bus.Emit<QuestCompletedEvent>(QuestCompletedEvent{43}); // plus personne : silencieux
		NkPrintln("après la destruction du manager, l'émission ne plante pas");

		// Un abonné qui se retire après son premier appel (corrigé le 26/12/2026 : bloquait avant).
		NkGameplayEventBus::SubscriptionId unique = 0;
		int32 fois = 0;
		unique = bus.Subscribe<QuestCompletedEvent>([&](const QuestCompletedEvent &e) {
			++fois;
			NkPrintln("première complétion de quête {}", e.questId);
			bus.Unsubscribe<QuestCompletedEvent>(unique);
		});
		bus.Emit<QuestCompletedEvent>(QuestCompletedEvent{1});
		bus.Emit<QuestCompletedEvent>(QuestCompletedEvent{2});
		NkPrintln("l'abonné unique a été appelé {} fois", fois);

		// La purge des abonnés retirés se fait au Drain : le canal compte encore l'abonné retiré avant.
		NkEventChannel<QuestCompletedEvent> canal;
		const auto h1 = canal.Subscribe([](const QuestCompletedEvent &) {});
		canal.Subscribe([](const QuestCompletedEvent &) {});
		canal.Unsubscribe(h1);
		NkPrintln("abonnés comptés avant la purge : {}", canal.HandlerCount());
		canal.Drain();
		NkPrintln("abonnés comptés après Drain : {}", canal.HandlerCount());
	}

	// ── Exemple 4 : la file remplie par un autre fil, drainée par le fil principal ──
	{
		NkGameplayEventBus bus;
		uint32 recus = 0, somme = 0;
		bus.Subscribe<NetworkMessageEvent>([&](const NetworkMessageEvent &m) {
			++recus; // ce rappel tourne dans le fil qui appelle Drain : ici le fil principal
			somme += m.valeur;
		});
		NkThread producteur([&bus](void *) {
			for (uint32 i = 1; i <= 100; ++i) {
				bus.Queue<NetworkMessageEvent>(NetworkMessageEvent{7, i}); // sûr depuis un autre fil
			}
		});
		producteur.Join();
		bus.Drain();
		NkPrintln("fil principal : {} messages reçus, somme {}", recus, somme);
	}

	// ── Exemple 5 : motifs avancés ──
	{
		NkGameplayEventBus bus;
		// Un événement ne se modifie pas dans un rappel (const T &) : il porte l'adresse du résultat.
		bus.Subscribe<DamageCalculationEvent>([](const DamageCalculationEvent &e) { *e.finalDamage *= 2.f; }); // critique
		bus.Subscribe<DamageCalculationEvent>([](const DamageCalculationEvent &e) { *e.finalDamage *= 0.5f; }); // armure
		float32 resultat = 50.f;
		bus.Emit<DamageCalculationEvent>(DamageCalculationEvent{50.f, &resultat});
		NkPrintln("dégâts finaux après les deux abonnés : {}", resultat);

		// Un abonné qui filtre ce qui ne l'intéresse pas.
		uint32 traites = 0;
		bus.Subscribe<TaggedEvent>([&traites](const TaggedEvent &e) {
			if (e.priority < 128) {
				return;
			}
			if ((e.category & 1u) == 0) {
				return;
			}
			++traites;
		});
		bus.Emit<TaggedEvent>(TaggedEvent{200, 1});
		bus.Emit<TaggedEvent>(TaggedEvent{10, 1}); // priorité trop basse
		bus.Emit<TaggedEvent>(TaggedEvent{200, 2}); // mauvaise catégorie
		NkPrintln("événements retenus par le filtre : {} sur 3", traites);
	}

	// ── Le canal seul ──
	{
		NkEventChannel<DamageEvent> canal;
		float32 total = 0.f;
		const auto id = canal.Subscribe([&total](const DamageEvent &e) { total += e.amount; });
		canal.Emit(DamageEvent{joueur, 10.f, ennemi}); // tout de suite
		canal.Queue(DamageEvent{ennemi, 5.f, joueur}); // au prochain Drain
		NkPrintln("canal : {} avant Drain", total);
		canal.Drain();
		NkPrintln("canal : {} après Drain", total);
		canal.Unsubscribe(id);
	}
	return 0;
}
