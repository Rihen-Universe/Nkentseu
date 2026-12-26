// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemples compilés de la page a_compiler/NkComponentPool.md : une réserve de composants (PushDefault, PushCopy,
// SwapRemove), le déplacement entre deux réserves (MoveFrom), l'itération sur le tableau brut (Data) et les
// étiquettes de taille nulle. Sortie comparée à ecs_reserve_composants.attendu.

#include "NKECS/Storage/NkComponentPool.h"
#include "NKECS/Core/NkTypeRegistry.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using nkentseu::NkPrintln;
using namespace nkentseu::ecs;

struct Health {
	float32 current;
	float32 max;
};
NK_COMPONENT(Health)

struct IsPlayer {};
NK_COMPONENT(IsPlayer)

int main() {
	// ── Exemple 1 : une réserve, des éléments, un retrait ──
	const ComponentMeta *meta = NkMetaOf<Health>();
	NkComponentPool pool(meta);
	const uint32 idx1 = pool.PushDefault();
	const uint32 idx2 = pool.PushDefault();
	const uint32 idx3 = pool.PushDefault();
	NkPrintln("lignes rendues : {} {} {}", idx1, idx2, idx3);
	pool.AtTyped<Health>(idx1)->current = 100.f;
	pool.AtTyped<Health>(idx1)->max = 100.f;
	pool.AtTyped<Health>(idx3)->current = 7.f;
	pool.AtTyped<Health>(idx3)->max = 9.f;
	// Une copie d'une valeur de la réserve elle-même (la forme de la page). Corrigé le 26/12/2026 : PushCopy retrouve la
	// source si la réserve doit grandir (voir tests/test_pool_copie_interne.cpp).
	Health *h1 = pool.AtTyped<Health>(idx1);
	const uint32 idx4 = pool.PushCopy(h1);
	NkPrintln("copie en ligne {} : {} / {}", idx4, pool.AtTyped<Health>(idx4)->current, pool.AtTyped<Health>(idx4)->max);
	NkPrintln("taille {}, la capacité couvre la taille : {}", pool.Size(), pool.Capacity() >= pool.Size() ? "oui" : "non");
	const uint32 deplacee = pool.SwapRemove(idx1);
	NkPrintln("SwapRemove(0) : l'ancienne ligne {} est venue en 0", deplacee);
	NkPrintln("ligne 0 = ancienne ligne 3 : {} / {}", pool.AtTyped<Health>(0)->current, pool.AtTyped<Health>(0)->max);
	NkPrintln("taille après retrait : {}", pool.Size());
	const uint32 dernier = pool.SwapRemove(pool.Size() - 1);
	NkPrintln("retirer la dernière ligne ne déplace rien : {}", dernier == NkComponentPool::kSwapRemoveNoSwap ? "oui" : "non");

	// ── Exemple 2 : déplacement d'une réserve à l'autre ──
	NkComponentPool src(meta);
	const uint32 srcIdx = src.PushDefault();
	src.AtTyped<Health>(srcIdx)->current = 50.f;
	src.AtTyped<Health>(srcIdx)->max = 100.f;
	NkComponentPool dst(meta);
	dst.MoveFrom(src, srcIdx);
	NkPrintln("après MoveFrom, la source garde sa case : taille {}", src.Size());
	src.SwapRemove(srcIdx);
	NkPrintln("valeur déplacée : {} / {}", dst.AtTyped<Health>(0)->current, dst.AtTyped<Health>(0)->max);
	NkPrintln("taille source {}, destination {}", src.Size(), dst.Size());

	// ── Exemple 3 : itération sur le tableau brut ──
	NkComponentPool grande(meta);
	for (int32 i = 0; i < 1000; ++i) {
		const uint32 idx = grande.PushDefault();
		grande.AtTyped<Health>(idx)->current = static_cast<float32>(i);
		grande.AtTyped<Health>(idx)->max = 100.f;
	}
	Health *donnees = grande.Data<Health>();
	const uint32 total = grande.Size();
	for (uint32 i = 0; i < total; ++i) {
		donnees[i].current += 10.f;
	}
	NkPrintln("{} composants mis à jour, premier {}, dernier {}", total, donnees[0].current, donnees[total - 1].current);

	// ── Exemple 4 : une étiquette ne prend aucune mémoire ──
	NkComponentPool etiquettes(NkMetaOf<IsPlayer>());
	const uint32 e1 = etiquettes.PushDefault();
	etiquettes.PushDefault();
	NkPrintln("étiquettes : taille {}, capacité {}", etiquettes.Size(), etiquettes.Capacity());
	NkPrintln("At rend nul pour une étiquette : {}", etiquettes.At(e1) == nullptr ? "oui" : "non");
	etiquettes.SwapRemove(e1);
	NkPrintln("après retrait : taille {}", etiquettes.Size());
	// Contre-épreuve : un composant ordinaire, lui, a une adresse.
	NkPrintln("At rend une adresse pour Health : {}", pool.At(0) != nullptr ? "oui" : "non");
	return 0;
}
