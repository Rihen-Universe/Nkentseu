/**
 * @file evenements.cpp
 * @brief Exemple de la documentation (NKECS) : le bus des événements de jeu, utilisé seul. Abonnement, émission
 *        immédiate, file différée vidée par Drain ou jetée par Clear, émission sans gabarit (celle des scripts) et
 *        désabonnement. Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à
 *        evenements.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKECS/Events/NkGameplayEventBus.h"
#include "NKECS/Core/NkTypeRegistry.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::ecs;

// Un événement est une simple structure.
struct DamageEvent {
	nk_int32 amount = 0;
};

// Un rappel sans gabarit (celui d'un script) : il reçoit ses données d'appelant et l'adresse de l'événement.
static void AddRawDamage(void *userData, const void *event) {
	*static_cast<nk_int32 *>(userData) += static_cast<const DamageEvent *>(event)->amount;
}

int main() {
	// Le bus range ses canaux dans un tableau de taille fixe : on le crée sur le tas.
	NkGameplayEventBus *bus = new NkGameplayEventBus();

	// [extrait:abonner]
	// Subscribe rend un identifiant, à garder pour se désabonner. Emit appelle les abonnés avant de rendre la main.
	nk_int32 recus = 0;
	const NkGameplayEventBus::SubscriptionId abonnement =
		bus->Subscribe<DamageEvent>([&recus](const DamageEvent &evt) { recus += evt.amount; });
	bus->Emit<DamageEvent>(DamageEvent{25});
	NkPrintln("dégâts après Emit : {}", recus);
	// [/extrait]

	// [extrait:differer]
	// Queue met l'événement en file : rien n'est appelé avant Drain (sûr pendant le parcours d'une requête).
	bus->Queue<DamageEvent>(DamageEvent{10});
	NkPrintln("en attente : {}, dégâts : {}", bus->HasPending() ? "oui" : "non", recus);
	bus->Drain();
	NkPrintln("après Drain, en attente : {}, dégâts : {}", bus->HasPending() ? "oui" : "non", recus);
	// [/extrait]

	// [extrait:vider]
	// Clear jette la file sans appeler personne (un changement de niveau, par exemple).
	bus->Queue<DamageEvent>(DamageEvent{99});
	bus->Clear();
	bus->Drain();
	NkPrintln("après Clear puis Drain, dégâts : {}", recus);
	// [/extrait]

	// [extrait:brut]
	// Sans gabarit : le type est désigné par son numéro dans le registre. EmitRaw atteint aussi les abonnés typés.
	nk_int32 recusBruts = 0;
	const NkComponentId typeDegats = NkTypeRegistry::Global().IdOf<DamageEvent>();
	const NkGameplayEventBus::SubscriptionId brut = bus->SubscribeRaw(typeDegats, &AddRawDamage, &recusBruts);
	const DamageEvent coup{7};
	bus->EmitRaw(typeDegats, &coup);
	NkPrintln("après EmitRaw : typé {}, sans gabarit {}", recus, recusBruts);
	bus->UnsubscribeRaw(brut);
	// [/extrait]

	// [extrait:desabonner]
	bus->Unsubscribe<DamageEvent>(abonnement);
	bus->Emit<DamageEvent>(DamageEvent{1000});
	NkPrintln("après Unsubscribe, dégâts : {}", recus);
	// [/extrait]

	delete bus;
	return 0;
}
