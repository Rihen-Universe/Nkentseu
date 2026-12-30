/**
 * @file ecs_archetype.cpp
 * @brief Exemples compilés de la page a_compiler/NkArchetype.md : un archétype fait à la main (AddEntity, GetComponent,
 *        ForEachRow, RemoveEntity), la migration entre deux archétypes (MigrateFrom), NkEntityIndex (Allocate, SetRecord,
 *        GetRecord, Free, générations) et l'accès direct aux tableaux (ComponentData, Entities).
 * @details Sortie comparée à ecs_archetype.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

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
	// ── Exemple 1 : un archétype à la main ──
	NkComponentMask masque;
	masque.Set(NkIdOf<Position>());
	masque.Set(NkIdOf<Velocity>());
	NkArchetype archetype(0, masque);
	const NkEntityId e1{0, 1};
	const NkEntityId e2{1, 1};
	const uint32 ligne1 = archetype.AddEntity(e1);
	const uint32 ligne2 = archetype.AddEntity(e2);
	NkPrintln("lignes : {} et {}, entités : {}", ligne1, ligne2, archetype.Count());

	Position *p1 = archetype.GetComponent<Position>(ligne1);
	if (p1 != nullptr) {
		p1->x = 10.f;
		p1->y = 20.f;
	}
	Velocity *v2 = archetype.GetComponent<Velocity>(ligne2);
	if (v2 != nullptr) {
		v2->vx = 1.f;
	}
	// Les composants d'une ligne neuve sont construits par défaut (à zéro ici).
	NkPrintln("p1 : {} {} {} ; v2.vx : {}", p1->x, p1->y, p1->z, v2->vx);

	archetype.GetComponent<Velocity>(ligne1)->vx = 3.f;
	archetype.ForEachRow([&archetype](uint32 ligne, NkEntityId id) {
		Position *p = archetype.GetComponent<Position>(ligne);
		Velocity *v = archetype.GetComponent<Velocity>(ligne);
		if (p != nullptr && v != nullptr) {
			p->x += v->vx;
		}
		NkPrintln("ligne {} entité ({}, {}) : x = {}", ligne, id.index, id.gen, p->x);
	});

	// Suppression par échange : la dernière entité vient boucher le trou.
	const NkEntityId deplacee = archetype.RemoveEntity(ligne1);
	NkPrintln("après RemoveEntity(0) : entités {}, déplacée vers la ligne 0 : ({}, {})", archetype.Count(), deplacee.index,
			  deplacee.gen);
	NkPrintln("la ligne 0 porte maintenant : ({}, {})", archetype.GetEntity(0).index, archetype.GetEntity(0).gen);

	// ── Exemple 2 : migration d'un archétype à l'autre ──
	NkComponentMask masquePos;
	masquePos.Set(NkIdOf<Position>());
	NkComponentMask masquePosVel;
	masquePosVel.Set(NkIdOf<Position>());
	masquePosVel.Set(NkIdOf<Velocity>());
	NkArchetype archPos(10, masquePos);
	NkArchetype archPosVel(11, masquePosVel);
	const NkEntityId e{5, 1};
	const uint32 srcLigne = archPos.AddEntity(e);
	archPos.GetComponent<Position>(srcLigne)->x = 5.f;
	const uint32 dstLigne = archPosVel.MigrateFrom(archPos, srcLigne, e);
	NkPrintln("après MigrateFrom, la source garde l'entité : {}", archPos.Count());
	archPos.RemoveEntity(srcLigne);
	NkPrintln("après RemoveEntity, source {} entité(s), destination {}", archPos.Count(), archPosVel.Count());
	NkPrintln("x conservé : {} ; vitesse neuve : {}", archPosVel.GetComponent<Position>(dstLigne)->x,
			  archPosVel.GetComponent<Velocity>(dstLigne)->vx);
	// Contre-épreuve : l'archétype sans Velocity ne la porte pas.
	NkPrintln("Position seule : GetComponent<Velocity> nul : {}",
			  archPos.GetComponent<Velocity>(0) == nullptr ? "oui" : "non");

	// ── Exemple 3 : NkEntityIndex (gros : sur le tas) ──
	NkEntityIndex *index = new NkEntityIndex();
	const NkEntityId a = index->Allocate();
	const NkEntityId b = index->Allocate();
	NkPrintln("a vivante : {}, b vivante : {}", index->IsAlive(a) ? "oui" : "non", index->IsAlive(b) ? "oui" : "non");
	index->SetRecord(a, 0, 10);
	index->SetRecord(b, 1, 5);
	const NkEntityRecord *rec = index->GetRecord(a);
	if (rec != nullptr) {
		NkPrintln("a est dans l'archétype {} à la ligne {}", rec->archetypeId, rec->row);
	}
	index->Free(a);
	NkPrintln("après Free, a vivante : {}", index->IsAlive(a) ? "oui" : "non");
	NkPrintln("GetRecord d'une entité libérée nul : {}", index->GetRecord(a) == nullptr ? "oui" : "non");
	const NkEntityId c = index->Allocate();
	NkPrintln("c reprend l'index de a : {}, avec une génération plus grande : {}", c.index == a.index ? "oui" : "non",
			  c.gen > a.gen ? "oui" : "non");
	NkPrintln("l'ancienne a reste invalide : {}", index->IsAlive(a) ? "non" : "oui");
	NkPrintln("entités vivantes : {}", index->AliveCount());
	delete index;

	// ── Exemple 4 : accès direct aux tableaux ──
	NkComponentMask masqueP;
	masqueP.Set(NkIdOf<Position>());
	NkArchetype arch(20, masqueP);
	for (uint32 i = 0; i < 1000; ++i) {
		arch.AddEntity(NkEntityId{i, 1});
	}
	Position *positions = arch.ComponentData<Position>();
	const uint32 nombre = arch.Count();
	for (uint32 i = 0; i < nombre; ++i) {
		positions[i].x += 1.f;
	}
	NkSpan<const NkEntityId> entites = arch.Entities();
	NkPrintln("{} entités, la dernière : ({}), x = {}", static_cast<int32>(entites.size), entites[nombre - 1].index,
			  positions[nombre - 1].x);
	return 0;
}
