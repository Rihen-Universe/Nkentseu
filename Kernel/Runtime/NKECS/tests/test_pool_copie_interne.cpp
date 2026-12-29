// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// =============================================================================
// test_pool_copie_interne : NkComponentPool::PushCopy(src) quand `src` pointe DANS la réserve elle-même.
//
// Le défaut (trouvé en compilant la page NkComponentPool) : PushCopy appelle Reserve(mSize + 1) AVANT de lire
// `src`. Quand la réserve est pleine, Reserve déplace les valeurs, détruit les anciennes et libère l'ancien
// tampon : `src` désigne alors de la mémoire détruite puis libérée. Exemple de la page :
//     Health *h1 = pool.AtTyped<Health>(idx1);  ...  pool.PushCopy(h1);
//
// Critères annoncés AVANT la mesure :
//   c1  réserve pleine, PushCopy(valeur de la ligne 0) : la nouvelle ligne vaut la ligne 0 ;
//   c2  réserve non pleine (aucune réallocation), même appel : même résultat (le cas qui marchait déjà) ;
//   c3  source extérieure à la réserve : même résultat (la correction ne doit pas la gêner) ;
//   c4  PushMove depuis une ligne de la réserve pleine : même garde.
// Le composant de l'essai pose -1 dans sa valeur quand on le détruit : une lecture après destruction se voit.
// Ce banc doit être ROUGE (c1) sur le code d'avant, VERT après la correction.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

#include "NKECS/Storage/NkComponentPool.h"
#include "NKECS/Core/NkTypeRegistry.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using nkentseu::NkPrintln;
using namespace nkentseu::ecs;

struct Fragile {
		int32 value = 0;
		Fragile() = default;
		Fragile(const Fragile &o) = default;

		Fragile(Fragile &&o) noexcept : value(o.value) {
		}

		Fragile &operator=(const Fragile &) = default;

		~Fragile() {
			value = -1; // une valeur détruite se reconnaît
		}

		// NkTypeRegistry (SwapAt) appelle swap(a, b) sans qualification : un type non trivial doit le fournir.
		friend void swap(Fragile &a, Fragile &b) noexcept {
			const int32 t = a.value;
			a.value = b.value;
			b.value = t;
		}
};
NK_COMPONENT(Fragile)

static int32 g_failures = 0;

static void Check(const char *name, bool ok) {
	NkPrintln("{} : {}", name, ok ? "OK" : "ECHEC");
	if (!ok) {
		++g_failures;
	}
}

int main() {
	const ComponentMeta *meta = NkMetaOf<Fragile>();

	// c1 : on remplit la réserve jusqu'à sa capacité, puis on copie la ligne 0 (adresse INTERNE).
	{
		NkComponentPool pool(meta);
		pool.PushDefault();
		pool.AtTyped<Fragile>(0)->value = 42;
		while (pool.Size() < pool.Capacity()) {
			pool.PushDefault();
		}
		const uint32 line = pool.PushCopy(pool.At(0));
		Check("c1 copie interne, réserve pleine", pool.AtTyped<Fragile>(line)->value == 42);
		Check("c1 la ligne 0 est intacte", pool.AtTyped<Fragile>(0)->value == 42);
	}
	// c2 : réserve non pleine.
	{
		NkComponentPool pool(meta);
		pool.PushDefault();
		pool.AtTyped<Fragile>(0)->value = 42;
		const uint32 line = pool.PushCopy(pool.At(0));
		Check("c2 copie interne, place disponible", pool.AtTyped<Fragile>(line)->value == 42);
	}
	// c3 : source extérieure, réserve pleine.
	{
		NkComponentPool pool(meta);
		pool.PushDefault();
		while (pool.Size() < pool.Capacity()) {
			pool.PushDefault();
		}
		Fragile pattern;
		pattern.value = 7;
		const uint32 line = pool.PushCopy(&pattern);
		Check("c3 source extérieure, réserve pleine", pool.AtTyped<Fragile>(line)->value == 7);
	}
	// c4 : PushMove depuis une ligne de la réserve pleine (même garde).
	{
		NkComponentPool pool(meta);
		pool.PushDefault();
		pool.AtTyped<Fragile>(0)->value = 42;
		while (pool.Size() < pool.Capacity()) {
			pool.PushDefault();
		}
		const uint32 line = pool.PushMove(pool.At(0));
		Check("c4 déplacement interne, réserve pleine", pool.AtTyped<Fragile>(line)->value == 42);
	}
	NkPrintln("échecs : {}", g_failures);
	return g_failures == 0 ? 0 : 1;
}
