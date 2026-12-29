// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// =============================================================================
// tests/test_entity_serialization.cpp
// =============================================================================
// Finition : SERIALISATION NIVEAU ENTITE / MONDE (NKECS).
//   - SerializeEntity / DeserializeEntity : une entite porteuse de plusieurs
//     composants reflechis -> archive (sous-objet par composant) -> JSON ->
//     archive -> entite vierge, verifie les valeurs.
//   - SerializeWorld / DeserializeWorld : plusieurs entites -> archive -> monde
//     reconstruit.
//
// Standalone (sans framework de test externe). Zero-STL cote moteur.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

#include <cstdio>

#include "NKECS/Core/NkTypeRegistry.h"
#include "NKECS/Reflect/NkReflect.h"
#include "NKECS/Reflect/NkReflectBridge.h"
#include "NKECS/Serialization/NkJsonSerialization.h"
#include "NKECS/Serialization/NkEntitySerialization.h"
#include "NKECS/World/NkWorld.h"

#include "NKSerialization/NkArchive.h"
#include "NKSerialization/JSON/NkJSONWriter.h"
#include "NKSerialization/JSON/NkJSONReader.h"

using namespace nkentseu;
using namespace nkentseu::ecs;
using namespace nkentseu::ecs::reflect;

static int s_pass = 0;
static int s_fail = 0;
#define EXPECT_TRUE(expr)                                                                                              \
	do {                                                                                                               \
		if (!(expr)) {                                                                                                 \
			printf("  FAIL [%s:%d] %s\n", __FILE__, __LINE__, #expr);                                                  \
			++s_fail;                                                                                                  \
		} else {                                                                                                       \
			++s_pass;                                                                                                  \
		}                                                                                                              \
	} while (0)
#define EXPECT_EQ(a, b) EXPECT_TRUE((a) == (b))

// =============================================================================
// COMPOSANTS DE TEST (deux composants reflechis)
// =============================================================================
struct Transform {
		float32 px, py, pz;
		float32 scale;
};
NK_COMPONENT(Transform)
NK_REFLECT_BEGIN(Transform)
NK_FIELD_EX(px, ::nkentseu::ecs::reflect::NkFieldType::NK_FieldType_Float_32)
NK_FIELD_EX(py, ::nkentseu::ecs::reflect::NkFieldType::NK_FieldType_Float_32)
NK_FIELD_EX(pz, ::nkentseu::ecs::reflect::NkFieldType::NK_FieldType_Float_32)
NK_FIELD_EX(scale, ::nkentseu::ecs::reflect::NkFieldType::NK_FieldType_Float_32)
NK_REFLECT_END(Transform)

struct Health {
		int32 current;
		int32 max;
		bool invincible;
};
NK_COMPONENT(Health)
NK_REFLECT_BEGIN(Health)
NK_FIELD_EX(current, ::nkentseu::ecs::reflect::NkFieldType::NK_FieldType_Int_32)
NK_FIELD_EX(max, ::nkentseu::ecs::reflect::NkFieldType::NK_FieldType_Int_32)
NK_FIELD_EX(invincible, ::nkentseu::ecs::reflect::NkFieldType::NK_FieldType_Bool)
NK_REFLECT_END(Health)

static void RegisterAll() {
	NkRegisterComponentReflection<Transform>();
	NkRegisterComponentReflection<Health>();
}

// =============================================================================
// TEST 1 : entite avec 2 composants -> JSON -> entite vierge
// =============================================================================
static void TestEntityRoundTrip() {
	printf("[TEST] SerializeEntity / DeserializeEntity (2 composants)\n");
	RegisterAll();

	NkWorld world;

	// Entite source.
	const NkEntityId e = world.CreateEntity();
	Transform t;
	t.px = 1.5f;
	t.py = -2.5f;
	t.pz = 10.25f;
	t.scale = 3.0f;
	Health h;
	h.current = 75;
	h.max = 100;
	h.invincible = true;
	world.Add<Transform>(e, t);
	world.Add<Health>(e, h);

	// Serialise l'entite -> archive (un sous-objet par composant).
	NkArchive ar;
	EXPECT_TRUE(serialization::SerializeEntity(world, e, ar));
	EXPECT_TRUE(ar.Has("Transform"));
	EXPECT_TRUE(ar.Has("Health"));

	// archive -> JSON -> archive.
	NkString json;
	EXPECT_TRUE(NkJSONWriter::WriteArchive(ar, json, true));
	printf("    JSON:\n%s\n", json.CStr());
	NkArchive ar2;
	NkString err;
	EXPECT_TRUE(NkJSONReader::ReadArchive(json.View(), ar2, &err));
	if (!err.Empty())
		printf("    parse err: %s\n", err.CStr());

	// Nouvelle entite VIERGE (sans composant) -> deserialise.
	const NkEntityId e2 = world.CreateEntity();
	EXPECT_TRUE(serialization::DeserializeEntity(world, e2, ar2));

	// Les composants doivent maintenant exister avec les bonnes valeurs.
	EXPECT_TRUE(world.Has<Transform>(e2));
	EXPECT_TRUE(world.Has<Health>(e2));

	const Transform *t2 = world.Get<Transform>(e2);
	const Health *h2 = world.Get<Health>(e2);
	EXPECT_TRUE(t2 != nullptr);
	EXPECT_TRUE(h2 != nullptr);
	if (t2) {
		EXPECT_TRUE(t2->px > 1.49f && t2->px < 1.51f);
		EXPECT_TRUE(t2->py > -2.51f && t2->py < -2.49f);
		EXPECT_TRUE(t2->pz > 10.24f && t2->pz < 10.26f);
		EXPECT_TRUE(t2->scale > 2.99f && t2->scale < 3.01f);
	}
	if (h2) {
		EXPECT_EQ(h2->current, 75);
		EXPECT_EQ(h2->max, 100);
		EXPECT_TRUE(h2->invincible);
	}
}

// =============================================================================
// TEST 2 : monde (plusieurs entites) -> JSON -> monde reconstruit
// =============================================================================
static void TestWorldRoundTrip() {
	printf("[TEST] SerializeWorld / DeserializeWorld\n");
	RegisterAll();

	NkWorld src;

	// 3 entites avec compositions differentes.
	const NkEntityId a = src.CreateEntity();
	{
		Transform t;
		t.px = 1;
		t.py = 2;
		t.pz = 3;
		t.scale = 1;
		src.Add<Transform>(a, t);
	}

	const NkEntityId b = src.CreateEntity();
	{
		Transform t;
		t.px = 4;
		t.py = 5;
		t.pz = 6;
		t.scale = 2;
		src.Add<Transform>(b, t);
		Health h;
		h.current = 30;
		h.max = 50;
		h.invincible = false;
		src.Add<Health>(b, h);
	}

	const NkEntityId c = src.CreateEntity();
	{
		Health h;
		h.current = 10;
		h.max = 10;
		h.invincible = true;
		src.Add<Health>(c, h);
	}

	EXPECT_EQ(src.EntityCount(), 3u);

	// Serialise tout le monde.
	NkArchive ar;
	EXPECT_TRUE(serialization::SerializeWorld(src, ar));
	EXPECT_TRUE(ar.Has("entities"));

	NkString json;
	EXPECT_TRUE(NkJSONWriter::WriteArchive(ar, json, true));
	printf("    World JSON (tronque):\n%.600s\n    ...\n", json.CStr());

	NkArchive ar2;
	NkString err;
	EXPECT_TRUE(NkJSONReader::ReadArchive(json.View(), ar2, &err));

	// Reconstruit dans un monde vierge.
	NkWorld dst;
	EXPECT_TRUE(serialization::DeserializeWorld(dst, ar2));
	EXPECT_EQ(dst.EntityCount(), 3u);

	// Compte les compositions par requete (independant des ids).
	int transforms = 0, healths = 0, both = 0;
	dst.Query<Transform>().ForEach([&](NkEntityId, Transform &) {
		// Une entité qui porte Transform.
		++transforms;
	});
	dst.Query<Health>().ForEach([&](NkEntityId, Health &) {
		// Une entité qui porte Health.
		++healths;
	});
	dst.Query<Transform, Health>().ForEach([&](NkEntityId, Transform &, Health &) {
		// Une entité qui porte les deux.
		++both;
	});
	EXPECT_EQ(transforms, 2); // a, b
	EXPECT_EQ(healths, 2);	  // b, c
	EXPECT_EQ(both, 1);		  // b

	// Verifie une valeur precise : l'entite Transform-only doit avoir px=1.
	bool foundPx1 = false, foundBoth = false;
	dst.Query<Transform>().ForEach([&](NkEntityId, Transform &t) {
		if (t.px > 0.99f && t.px < 1.01f)
			foundPx1 = true;
	});
	dst.Query<Transform, Health>().ForEach([&](NkEntityId, Transform &t, Health &h) {
		if (t.px > 3.99f && t.px < 4.01f && h.current == 30 && h.max == 50)
			foundBoth = true;
	});
	EXPECT_TRUE(foundPx1);
	EXPECT_TRUE(foundBoth);
}

// =============================================================================
// TEST 3 (27/11/2026, ecs-std-6) : la TABLE DE CORRESPONDANCE des NkEntityId.
// CRITÈRES (écrits AVANT la mesure) : un composant NK_REFLECT « Lien » (cible : EntityId, poids). Dans src, a -> b,
// b -> a, c -> x (x vivant, HORS de la liste écrite {a, b, c}). Écrits par SerializeEntities, passés en JSON, relus par
// DeserializeEntities dans un monde DÉJÀ PEUPLÉ (5 entités, 2 détruites puis recréées : index et générations
// différents de src) : a'.cible == b', b'.cible == a', c'.cible nul ; poids 1, 2, 3 ; écriture : 2 liées, 1 hors
// du fichier ; relecture : 2 liées, 1 nulle. Une archive à l'ANCIENNE (cible = un Pack() brut, en nombre) : relue
// NULLE (jamais l'index brut), 1 hors du fichier. Contre-épreuve (mutation MT, sans la table) : a'.cible != b'.
// =============================================================================
struct Link {
		NkEntityId target;
		float32 weight;
};
NK_COMPONENT(Link)
NK_REFLECT_BEGIN(Link)
NK_FIELD_EX(target, ::nkentseu::ecs::reflect::NkFieldType::NK_FieldType_Entity_ID)
NK_FIELD_EX(weight, ::nkentseu::ecs::reflect::NkFieldType::NK_FieldType_Float_32)
NK_REFLECT_END(Link)

static void TestEntityRefTable() {
	printf("[TEST] table de correspondance des NkEntityId\n");
	NkRegisterComponentReflection<Link>();

	NkWorld *src = new NkWorld();
	const NkEntityId x = src->CreateEntity();
	const NkEntityId a = src->CreateEntity();
	const NkEntityId b = src->CreateEntity();
	const NkEntityId c = src->CreateEntity();
	src->Add<Link>(a, Link{b, 1.f});
	src->Add<Link>(b, Link{a, 2.f});
	src->Add<Link>(c, Link{x, 3.f});
	const NkEntityId list[3] = {a, b, c};
	NkArchive ar;
	serialization::NkEntityRefStats written;
	EXPECT_TRUE(serialization::SerializeEntities(*src, list, 3u, ar, &written));
	NkString json;
	EXPECT_TRUE(NkJSONWriter::WriteArchive(ar, json, false));
	printf("    JSON : %.400s\n", json.CStr());

	NkWorld *dst = new NkWorld();
	NkEntityId populated[5];
	for (int i = 0; i < 5; ++i) {
		populated[i] = dst->CreateEntity();
	}
	dst->Destroy(populated[1]);
	dst->Destroy(populated[3]);
	(void)dst->CreateEntity();
	NkArchive ar2;
	NkString err;
	EXPECT_TRUE(NkJSONReader::ReadArchive(json.View(), ar2, &err));
	NkVector<NkEntityId> newIds;
	serialization::NkEntityRefStats reread;
	EXPECT_TRUE(serialization::DeserializeEntities(*dst, ar2, &newIds, &reread));
	EXPECT_EQ(newIds.Size(), static_cast<nk_size>(3));
	const Link *linkA = newIds.Size() == 3 ? dst->Get<Link>(newIds[0]) : nullptr;
	const Link *lb = newIds.Size() == 3 ? dst->Get<Link>(newIds[1]) : nullptr;
	const Link *lc = newIds.Size() == 3 ? dst->Get<Link>(newIds[2]) : nullptr;
	const bool three = linkA != nullptr && lb != nullptr && lc != nullptr;
	printf("    ecrit : %u liees, %u nulles, %u hors ; relu : %u liees, %u nulles, %u hors\n", written.linked,
		   written.nulls, written.outsideFile, reread.linked, reread.nulls, reread.outsideFile);
	if (three) {
		printf("    a' (%u,%u) -> (%u,%u) ; b' (%u,%u) -> (%u,%u) ; c' -> valide %d ; src a (%u,%u) b (%u,%u)\n",
			   newIds[0].index, newIds[0].gen, linkA->target.index, linkA->target.gen, newIds[1].index, newIds[1].gen,
			   lb->target.index, lb->target.gen, lc->target.IsValid() ? 1 : 0, a.index, a.gen, b.index, b.gen);
	}
	EXPECT_TRUE(three);
	EXPECT_TRUE(three && linkA->target == newIds[1]);
	EXPECT_TRUE(three && lb->target == newIds[0]);
	EXPECT_TRUE(three && !lc->target.IsValid());
	EXPECT_TRUE(three && linkA->weight == 1.f && lb->weight == 2.f && lc->weight == 3.f);
	EXPECT_TRUE(!(newIds.Size() == 3 && newIds[0] == a)); // le monde peuplé donne bien d'autres index
	EXPECT_EQ(written.linked, 2u);
	EXPECT_EQ(written.outsideFile, 1u);
	EXPECT_EQ(reread.linked, 2u);
	EXPECT_EQ(reread.nulls, 1u);
	EXPECT_EQ(reread.outsideFile, 0u);

	// Une archive à l'ANCIENNE : la cible en Pack() brut (un nombre), qui désigne une entité VIVANTE de dst.
	NkArchive link;
	// Les clés suivent les noms réfléchis du composant de ce banc (Link, target, weight).
	link.SetUInt64("target", populated[0].Pack());
	link.SetFloat32("weight", 4.f);
	NkArchive ent;
	ent.SetUInt32("id", 1u);
	ent.SetObject("Link", link);
	NkVector<NkArchive> one;
	one.PushBack(ent);
	NkArchive old;
	old.SetObjectArray("entities", one);
	NkVector<NkEntityId> newId;
	serialization::NkEntityRefStats raw;
	EXPECT_TRUE(serialization::DeserializeEntities(*dst, old, &newId, &raw));
	const Link *ld = newId.Size() == 1 ? dst->Get<Link>(newId[0]) : nullptr;
	printf("    ancienne : cible valide %d, poids %.1f, %u hors\n", ld != nullptr && ld->target.IsValid() ? 1 : 0,
		   ld != nullptr ? ld->weight : -1.f, raw.outsideFile);
	EXPECT_TRUE(ld != nullptr && !ld->target.IsValid());
	EXPECT_TRUE(ld != nullptr && ld->weight == 4.f);
	EXPECT_EQ(raw.outsideFile, 1u);
	delete dst;
	delete src;
}

int main() {
	printf("======================================================\n");
	printf("  NKECS - Serialisation niveau ENTITE / MONDE\n");
	printf("======================================================\n");

	TestEntityRoundTrip();
	TestWorldRoundTrip();
	TestEntityRefTable();

	printf("======================================================\n");
	printf("  Results: %d passed, %d failed\n", s_pass, s_fail);
	printf("======================================================\n");
	return s_fail > 0 ? 1 : 0;
}
