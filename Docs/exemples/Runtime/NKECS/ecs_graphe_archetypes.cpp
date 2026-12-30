/**
 * @file ecs_graphe_archetypes.cpp
 * @brief Exemples compilés de la page a_compiler/NkArchetypeGraph.md : le graphe (EmptyId, GetOrCreate, Get, Count),
 *        les transitions en cache (AddComponent, RemoveComponent), ForEachMatching, et le changement de composants d'une
 *        entité (graphe + NkEntityIndex + MigrateFrom). Sortie comparée à ecs_graphe_archetypes.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKECS/Storage/NkArchetypeGraph.h"
#include "NKECS/Storage/NkArchetype.h"
#include "NKECS/Core/NkTypeRegistry.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using nkentseu::NkPrintln;
using namespace nkentseu::ecs;

struct Position {
	float32 x, y, z;
};
struct Velocity {
	float32 vx, vy, vz;
};
NK_COMPONENT(Position)
NK_COMPONENT(Velocity)

int main() {
	// Le graphe est gros (tables de taille fixe) : sur le tas.
	// ── Exemple 1 : le graphe, l'archétype vide, un archétype à Position ──
	NkArchetypeGraph *graphe = new NkArchetypeGraph();
	const NkArchetypeId videId = graphe->EmptyId();
	NkPrintln("l'archétype vide a {} entités, le graphe en compte {}", graphe->Get(videId)->Count(), graphe->Count());

	NkComponentMask masquePos;
	masquePos.Set(NkIdOf<Position>());
	const NkArchetypeId posId = graphe->GetOrCreate(masquePos);
	NkPrintln("GetOrCreate une seconde fois rend le même archétype : {}", graphe->GetOrCreate(masquePos) == posId ? "oui" : "non");
	graphe->Get(posId)->AddEntity(NkEntityId{0, 1});
	NkPrintln("le graphe contient {} archétypes, Position en porte {}", graphe->Count(), graphe->Get(posId)->Count());

	// ── Exemple 2 : les transitions, avec cache ──
	const NkComponentId velId = NkIdOf<Velocity>();
	const NkArchetypeId posVelId = graphe->AddComponent(posId, velId);
	const uint32 avant = graphe->Count();
	const NkArchetypeId enCache = graphe->AddComponent(posId, velId);
	NkPrintln("AddComponent deux fois = même archétype : {}, rien de créé : {}", enCache == posVelId ? "oui" : "non",
			  graphe->Count() == avant ? "oui" : "non");
	const NkArchetypeId retour = graphe->RemoveComponent(posVelId, velId);
	NkPrintln("RemoveComponent retombe sur l'original : {}", retour == posId ? "oui" : "non");
	const NkArchetype *archPosVel = graphe->Get(posVelId);
	NkPrintln("signature Position+Velocity : {} {}", archPosVel->Mask().Has(NkIdOf<Position>()) ? "oui" : "non",
			  archPosVel->Mask().Has(velId) ? "oui" : "non");

	// ── Exemple 3 : les archétypes qui correspondent à une requête ──
	// Un archétype VIDE n'est jamais listé : on y met une entité chacun.
	graphe->Get(posVelId)->AddEntity(NkEntityId{1, 1});
	NkComponentMask requis;
	requis.Set(NkIdOf<Position>());
	NkComponentMask exclu;
	exclu.Set(velId);
	NkComponentMask aucunExclu;
	graphe->ForEachMatching(requis, exclu, [](NkArchetype *arch) {
		NkPrintln("avec Position, sans Velocity : archétype {} ({} entité)", arch->Id(), arch->Count());
	});
	graphe->ForEachMatching(requis, aucunExclu, [](NkArchetype *arch) {
		NkPrintln("avec Position : archétype {} ({} entité)", arch->Id(), arch->Count());
	});
	// Contre-épreuve : sans entité, l'archétype Velocity seul n'est pas listé.
	NkComponentMask masqueVel;
	masqueVel.Set(velId);
	graphe->GetOrCreate(masqueVel);
	uint32 listes = 0;
	NkComponentMask seulVel;
	seulVel.Set(velId);
	graphe->ForEachMatching(seulVel, aucunExclu, [&listes](NkArchetype *) { ++listes; });
	NkPrintln("archétypes avec Velocity listés : {} (le vide Velocity seul est ignoré)", listes);

	// ── Exemple 4 : ajouter puis retirer un composant à une entité ──
	NkArchetypeGraph *g2 = new NkArchetypeGraph();
	NkEntityIndex *index = new NkEntityIndex();
	const NkEntityId entite = index->Allocate();
	const NkArchetypeId src = g2->EmptyId();
	const NkArchetypeId dst = g2->AddComponent(src, NkIdOf<Position>());
	const uint32 ligne = g2->Get(dst)->AddEntity(entite);
	index->SetRecord(entite, dst, ligne);

	const NkArchetypeId src2 = index->GetRecord(entite)->archetypeId;
	const uint32 srcLigne = index->GetRecord(entite)->row;
	const NkArchetypeId dst2 = g2->AddComponent(src2, velId);
	NkArchetype *archSrc = g2->Get(src2);
	NkArchetype *archNeuve = g2->Get(dst2);
	const uint32 nouvelleLigne = archNeuve->MigrateFrom(*archSrc, srcLigne, entite);
	archSrc->RemoveEntity(srcLigne);
	index->SetRecord(entite, dst2, nouvelleLigne);
	NkPrintln("l'entité a Position et Velocity : {}",
			  (archNeuve->Has(NkIdOf<Position>()) && archNeuve->Has(velId)) ? "oui" : "non");
	NkPrintln("l'ancien archétype est vide : {}", archSrc->Empty() ? "oui" : "non");
	NkPrintln("l'index la place dans l'archétype d'arrivée : {}", index->GetRecord(entite)->archetypeId == dst2 ? "oui" : "non");

	delete index;
	delete g2;
	delete graphe;
	return 0;
}
