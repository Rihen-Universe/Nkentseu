// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// =============================================================================
// test_free_list — la liste des indices libres de NkEntityIndex (25/11/2026).
//
// Le défaut (trouvé par l'étape 8 du monde ouvert, NkCellulesSystem) : la liste des
// indices libres (Storage/NkArchetype.h, NkEntityIndex::FreeList) est un tableau fixe de
// 256 places ; au-delà, un indice libéré est PERDU. Deux conséquences :
//   • EntityCount() = indices servis - taille de la liste : les indices perdus comptent
//     comme vivants ;
//   • un indice perdu ne revient jamais : un monde qui crée et détruit sans cesse (un
//     monde ouvert qui charge et décharge ses cellules) atteint kMaxEntities (2^20) et
//     CreateEntity rend Invalid.
//
// Critères annoncés AVANT la mesure (25/11) :
//   f1  1 000 entités créées puis détruites : EntityCount() == 0, et aucune n'est vivante ;
//   f2  2 000 tours de 1 000 créations puis 1 000 destructions (2 000 000 créations, plus
//       que 2^20) : aucune création ne rend Invalid, et le plus grand indice servi reste
//       sous 1 000 (les indices reviennent) ;
//   f3  sous 256 libérations en attente, la suite (indice, génération) d'un scénario fixe
//       garde son empreinte : celle relevée sur le binaire d'AVANT la correction.
// Ce banc tourne d'abord sur le code d'avant : f1 et f2 doivent y être ROUGES (le défaut
// reproduit), f3 y donne l'empreinte de référence.
//
// MESURE SUR LE BINAIRE D'AVANT (25/11, 15 h 50) : f1 ROUGE (EntityCount 744), f2 ROUGE
// (439 680 créations Invalid à partir du tour 1 409, plus grand indice 1 048 575), f3 :
// empreinte 0x95A6617B. Le défaut est reproduit ; 0x95A6617B devient la référence de f3.
// APRÈS la correction, la contre-épreuve dans le même binaire :
//   ce  NkWorld::SetLegacyFreeListCap(256), l'ancienne liste : f1 et f2 doivent rougir, et
//       f3 garder la même empreinte (sous 256, les deux listes sont la même pile).
//
// Le style suit les autres bancs de NKECS (printf de <cstdio>, un cas par fonction, le
// monde sur le tas : un NkWorld pèse lourd).
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

#include <cstdio>

#include "NKECS/World/NkWorld.h"

using namespace nkentseu;
using namespace nkentseu::ecs;

static int s_pass = 0;
static int s_fail = 0;

static void Verdict(const char *name, bool ok, const char *detail) {
	if (ok)
		++s_pass;
	else
		++s_fail;
	printf("  [%s] %s : %s\n", ok ? "OK  " : "FAIL", name, detail);
}

static uint32 Fnv(uint32 h, uint32 v) {
	for (uint32 k = 0; k < 4u; ++k) {
		h ^= (v >> (8u * k)) & 0xFFu;
		h *= 16777619u;
	}
	return h;
}

static constexpr uint32 kFingerprintBefore = 0x95A6617Bu; // f3, relevée sur le binaire d'avant

// f1 : 1 000 créées puis détruites ; `ancienne` : la liste plafonnée (contre-épreuve)
static bool Case_f1(bool old, char *d, usize nd) {
	NkWorld *w = new NkWorld();
	if (old)
		w->SetLegacyFreeListCap(256u);
	NkVector<NkEntityId> ids;
	for (uint32 i = 0; i < 1000u; ++i)
		ids.PushBack(w->CreateEntity());
	for (uint32 i = 0; i < 1000u; ++i)
		w->Destroy(ids[i]);
	uint32 alive = 0;
	for (uint32 i = 0; i < 1000u; ++i)
		alive += w->IsAlive(ids[i]) ? 1u : 0u;
	snprintf(d, nd, "EntityCount %u (attendu 0), vivantes %u (attendu 0)", w->EntityCount(), alive);
	const bool ok = w->EntityCount() == 0u && alive == 0u;
	delete w;
	return ok;
}

// f2 : 2 000 tours de 1 000 créations puis 1 000 destructions
static bool Case_f2(bool old, char *d, usize nd) {
	NkWorld *w = new NkWorld();
	if (old)
		w->SetLegacyFreeListCap(256u);
	NkVector<NkEntityId> ids;
	ids.Resize(1000u);
	uint32 invalid = 0, firstRound = 0xFFFFFFFFu, largest = 0;
	for (uint32 t = 0; t < 2000u; ++t) {
		for (uint32 i = 0; i < 1000u; ++i) {
			ids[i] = w->CreateEntity();
			if (!ids[i].IsValid()) {
				++invalid;
				if (firstRound == 0xFFFFFFFFu)
					firstRound = t;
			} else if (ids[i].index > largest) {
				largest = ids[i].index;
			}
		}
		for (uint32 i = 0; i < 1000u; ++i)
			if (ids[i].IsValid())
				w->Destroy(ids[i]);
	}
	snprintf(d, nd, "%u creations Invalid (premier tour : %d), plus grand indice %u (attendu < 1000), EntityCount %u",
			 invalid, firstRound == 0xFFFFFFFFu ? -1 : (int)firstRound, largest, w->EntityCount());
	const bool ok = invalid == 0u && largest < 1000u;
	delete w;
	return ok;
}

// f3 : un scénario fixe, jamais plus de 256 libérations en attente
static uint32 Scenario(bool old) {
	NkWorld *w = new NkWorld();
	if (old)
		w->SetLegacyFreeListCap(256u);
	NkVector<NkEntityId> alive;
	uint32 h = 2166136261u;
	uint32 rng = 12345u;
	for (uint32 t = 0; t < 50u; ++t) {
		for (uint32 i = 0; i < 200u; ++i) {
			const NkEntityId e = w->CreateEntity();
			h = Fnv(h, e.index);
			h = Fnv(h, e.gen);
			alive.PushBack(e);
		}
		// 150 destructions dans un ordre tiré (au plus 150 en attente : < 256)
		for (uint32 k = 0; k < 150u && !alive.Empty(); ++k) {
			rng = rng * 1664525u + 1013904223u;
			const usize j = (usize)((rng >> 8) % (uint32)alive.Size());
			w->Destroy(alive[j]);
			alive[j] = alive[alive.Size() - 1u];
			alive.PopBack();
		}
		h = Fnv(h, w->EntityCount());
	}
	delete w;
	return h;
}

int main() {
	printf("======================================================\n");
	printf("  NKECS - La liste des indices libres (NkEntityIndex)\n");
	printf("======================================================\n");
	char d[240];
	Verdict("f1", Case_f1(false, d, sizeof(d)), d);
	Verdict("f2", Case_f2(false, d, sizeof(d)), d);
	const uint32 h = Scenario(false);
	snprintf(d, sizeof(d), "empreinte 0x%08X (binaire d'avant : 0x%08X)", h, kFingerprintBefore);
	Verdict("f3", h == kFingerprintBefore, d);
	// la contre-épreuve : l'ancienne liste plafonnée, dans ce même binaire
	const bool r1 = Case_f1(true, d, sizeof(d));
	printf("     (ancienne liste, f1 : %s)\n", d);
	const bool r2 = Case_f2(true, d, sizeof(d));
	printf("     (ancienne liste, f2 : %s)\n", d);
	const uint32 ha = Scenario(true);
	snprintf(d, sizeof(d), "ancienne liste : f1 %s, f2 %s (les deux doivent rougir), f3 0x%08X (doit etre 0x%08X)",
			 r1 ? "VERT" : "ROUGE", r2 ? "VERT" : "ROUGE", ha, kFingerprintBefore);
	Verdict("ce", !r1 && !r2 && ha == kFingerprintBefore, d);
	printf("======================================================\n");
	printf("  Results: %d passed, %d failed\n", s_pass, s_fail);
	printf("======================================================\n");
	return s_fail > 0 ? 1 : 0;
}
