// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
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
// =============================================================================

#include "NKECS/Storage/NkComponentPool.h"
#include "NKECS/Core/NkTypeRegistry.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using nkentseu::NkPrintln;
using namespace nkentseu::ecs;

struct Fragile {
	int32 valeur = 0;
	Fragile() = default;
	Fragile(const Fragile &o) = default;
	Fragile(Fragile &&o) noexcept : valeur(o.valeur) {
	}
	Fragile &operator=(const Fragile &) = default;
	~Fragile() {
		valeur = -1; // une valeur détruite se reconnaît
	}
	// NkTypeRegistry (SwapAt) appelle swap(a, b) sans qualification : un type non trivial doit le fournir.
	friend void swap(Fragile &a, Fragile &b) noexcept {
		const int32 t = a.valeur;
		a.valeur = b.valeur;
		b.valeur = t;
	}
};
NK_COMPONENT(Fragile)

static int32 g_echecs = 0;
static void Verifier(const char *nom, bool ok) {
	NkPrintln("{} : {}", nom, ok ? "OK" : "ECHEC");
	if (!ok) {
		++g_echecs;
	}
}

int main() {
	const ComponentMeta *meta = NkMetaOf<Fragile>();

	// c1 : on remplit la réserve jusqu'à sa capacité, puis on copie la ligne 0 (adresse INTERNE).
	{
		NkComponentPool pool(meta);
		pool.PushDefault();
		pool.AtTyped<Fragile>(0)->valeur = 42;
		while (pool.Size() < pool.Capacity()) {
			pool.PushDefault();
		}
		const uint32 ligne = pool.PushCopy(pool.At(0));
		Verifier("c1 copie interne, réserve pleine", pool.AtTyped<Fragile>(ligne)->valeur == 42);
		Verifier("c1 la ligne 0 est intacte", pool.AtTyped<Fragile>(0)->valeur == 42);
	}
	// c2 : réserve non pleine.
	{
		NkComponentPool pool(meta);
		pool.PushDefault();
		pool.AtTyped<Fragile>(0)->valeur = 42;
		const uint32 ligne = pool.PushCopy(pool.At(0));
		Verifier("c2 copie interne, place disponible", pool.AtTyped<Fragile>(ligne)->valeur == 42);
	}
	// c3 : source extérieure, réserve pleine.
	{
		NkComponentPool pool(meta);
		pool.PushDefault();
		while (pool.Size() < pool.Capacity()) {
			pool.PushDefault();
		}
		Fragile modele;
		modele.valeur = 7;
		const uint32 ligne = pool.PushCopy(&modele);
		Verifier("c3 source extérieure, réserve pleine", pool.AtTyped<Fragile>(ligne)->valeur == 7);
	}
	// c4 : PushMove depuis une ligne de la réserve pleine (même garde).
	{
		NkComponentPool pool(meta);
		pool.PushDefault();
		pool.AtTyped<Fragile>(0)->valeur = 42;
		while (pool.Size() < pool.Capacity()) {
			pool.PushDefault();
		}
		const uint32 ligne = pool.PushMove(pool.At(0));
		Verifier("c4 déplacement interne, réserve pleine", pool.AtTyped<Fragile>(ligne)->valeur == 42);
	}
	NkPrintln("échecs : {}", g_echecs);
	return g_echecs == 0 ? 0 : 1;
}
