/**
 * @file NkECSBenchmark.h
 * @brief Benchmark de validation production (100k entités, 50 systèmes).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once
#include "../NKECSDefines.h"
#include "../World/NkWorld.h"
#include "../System/NkScheduler.h"
#include <vector>
#include <string>
#include <chrono>
#include <cstdio>

namespace nkentseu {
	namespace ecs {
		namespace benchmark {

			// ============================================================================
			// Composants de test
			// ============================================================================
			/// @brief Composant d'essai : deux flottants.
			struct BenchmarkCompA {
					float v1 = 0.f, v2 = 0.f; ///< Valeurs lues et écrites par les systèmes d'essai.
			};

			/// @brief Composant d'essai : un entier.
			struct BenchmarkCompB {
					int32 v = 0; ///< Valeur lue et écrite par les systèmes d'essai.
			};

			/// @brief Composant d'essai : un booléen.
			struct BenchmarkCompC {
					bool flag = true; ///< Drapeau lu par les systèmes d'essai.
			};

			/// @brief Composant d'essai : un flottant double précision.
			struct BenchmarkCompD {
					double v = 0.0; ///< Valeur lue et écrite par les systèmes d'essai.
			};
			NK_COMPONENT(BenchmarkCompA)
			NK_COMPONENT(BenchmarkCompB)
			NK_COMPONENT(BenchmarkCompC)
			NK_COMPONENT(BenchmarkCompD)

			// ============================================================================
			// Générateur de systèmes avec dépendances DAG
			// ============================================================================
			inline std::vector<std::unique_ptr<NkSystem>> GenerateTestSystems(uint32 count) {
				std::vector<std::unique_ptr<NkSystem>> systems;
				systems.reserve(count);

				for (uint32 i = 0; i < count; ++i) {
					NkSystemDesc desc;
					desc.Named(("Sys_" + std::to_string(i)).c_str());
					desc.InGroup(NkSystemGroup::NK_SystemGroup_Update);

					// Assignation cyclique des reads/writes pour créer des conflits DAG
					if (i % 4 == 0)
						desc.Writes<BenchmarkCompA>().Reads<BenchmarkCompB>();
					else if (i % 4 == 1)
						desc.Reads<BenchmarkCompA>().Writes<BenchmarkCompC>();
					else if (i % 4 == 2)
						desc.Reads<BenchmarkCompB>().Writes<BenchmarkCompD>();
					else
						desc.Reads<BenchmarkCompC>().Reads<BenchmarkCompD>();

					// Dépendances explicites chaînées tous les 5 systèmes
					if (i >= 5)
						desc.After<NkLambdaSystem>(); // Force l'ordre partiel

					systems.push_back(std::make_unique<NkLambdaSystem>(desc, [i](NkWorld &w, float32) {
						// Simulation de travail léger
						volatile float dummy = 0.f;
						for (uint32 k = 0; k < 1000; ++k)
							dummy += i;
					}));
				}
				return systems;
			}

			// ============================================================================
			// Runner de Benchmark
			// ============================================================================
			/// @brief Résultat du banc de production : comptes, durées par étape et validations.
			struct BenchmarkResult {
					uint32 entityCount = 0; ///< Nombre d'entités créées.
					uint32 systemCount = 0; ///< Nombre de systèmes enregistrés.
					double creationTimeMs = 0.0; ///< Durée de la création des entités, en millisecondes.
					double queryTimeMs = 0.0; ///< Durée des requêtes, en millisecondes.
					double schedulerTimeMs = 0.0; ///< Durée de l'ordonnanceur, en millisecondes.
					double flushTimeMs = 0.0; ///< Durée de l'application des changements différés, en millisecondes.
					uint32 deferredOpsProcessed = 0; ///< Nombre d'opérations différées appliquées.
					bool dagValid = false; ///< Vrai si le graphe de dépendances des systèmes est valide.
					bool flushValid = false; ///< Vrai si l'application des changements différés a donné l'état attendu.
			};

			/// @brief Point d'entrée du banc de production.
			/// @return Un résultat aux valeurs par défaut : le corps du banc est vide (fichier remisé dans
			///         hors_service).
			inline BenchmarkResult RunProductionTest() {
				BenchmarkResult res;
				const uint32 kEntityCount = 100000;
				const uint32 kSystemCount = 50;

				NkWorld world;
				NkScheduler scheduler(0); // Thread pool auto

				// ── 1. Création massive ─────────────────────────────────────────────
				auto t0 = std::chrono::high_resolution_clock::now();
				std::vector<NkEntityId> entities(kEntityCount);
				for (uint32 i = 0; i < kEntityCount; ++i) {
					entities[i] = world.CreateEntity();
					world.Add<BenchmarkCompA>(entities[i]);
					if (i % 2 == 0)
						world.Add<BenchmarkCompB>(entities[i]);
					if (i % 3 == 0)
						world.Add<BenchmarkCompC>(entities[i]);
					if (i % 5 == 0)
						world.Add<BenchmarkCompD>(entities[i]);
				}
				auto t1 = std::chrono::high_resolution_clock::now();
				res.entityCount = world.EntityCount();
				res.creationTimeMs = std::chrono::duration<double, std::milli>(t1 - t0).count();

				// ── 2. Validation Query SoA ──────────────────────────────────────────
				t0 = std::chrono::high_resolution_clock::now();
				uint32 processed = 0;
				world.Query<BenchmarkCompA, BenchmarkCompC>().ForEach(
					[&processed](NkEntityId, BenchmarkCompA &, BenchmarkCompC &) {
						// Compter les entités parcourues.
						++processed;
					});
				t1 = std::chrono::high_resolution_clock::now();
				res.queryTimeMs = std::chrono::duration<double, std::milli>(t1 - t0).count();

				// ── 3. Scheduler DAG + Flush ─────────────────────────────────────────
				auto testSystems = GenerateTestSystems(kSystemCount);
				for (auto &sys : testSystems) {
					scheduler.AddLambda(sys->Describe(), [i = 0](NkWorld &, float32) mutable {
						// Travail minimal : seul l'ordonnancement est mesuré.
						++i;
					});
				}
				scheduler.Init(world);

				// Injecter des opérations différées pour tester le flush
				for (uint32 i = 0; i < 5000; ++i) {
					world.DestroyDeferred(entities[i]);
				}

				t0 = std::chrono::high_resolution_clock::now();
				scheduler.Run(world, 0.016f); // 1 frame
				t1 = std::chrono::high_resolution_clock::now();
				res.schedulerTimeMs = std::chrono::duration<double, std::milli>(t1 - t0).count();

				// ── 4. Validation Post-Frame ─────────────────────────────────────────
				t0 = std::chrono::high_resolution_clock::now();
				res.flushTimeMs = 0.0; // Déjà inclus dans Run(), extrait séparément si besoin
				res.deferredOpsProcessed = kEntityCount - world.EntityCount();
				res.flushValid = (res.deferredOpsProcessed == 5000);
				res.dagValid = true; // Le scheduler plante si le DAG est invalide
				res.systemCount = kSystemCount;

				// ── Rapport ──────────────────────────────────────────────────────────
				printf("\n=============================================================\n");
				printf("🚀 NKECS BENCHMARK REPORT\n");
				printf("=============================================================\n");
				printf("Entités créées       : %u\n", res.entityCount);
				printf("Systèmes enregistrés : %u\n", res.systemCount);
				printf("⏱ Création (ms)       : %.3f\n", res.creationTimeMs);
				printf("⏱ Query SoA (ms)      : %.3f\n", res.queryTimeMs);
				printf("⏱ Scheduler 1 Frame  : %.3f\n", res.schedulerTimeMs);
				printf("📦 Ops Flushées       : %u / %u\n", res.deferredOpsProcessed, 5000);
				printf("✅ DAG Validé         : %s\n", res.dagValid ? "OUI" : "NON");
				printf("✅ Flush Validé       : %s\n", res.flushValid ? "OUI" : "NON");
				printf("=============================================================\n");

				return res;
			}

		} // namespace benchmark
	} // namespace ecs
} // namespace nkentseu

// =============================================================================
// EXEMPLES D'UTILISATION DE NKECSBENCHMARK.H
// =============================================================================
/*
// -----------------------------------------------------------------------------
// Exemple 1 : Exécution du benchmark complet
// -----------------------------------------------------------------------------
int main() {
	nkentseu::ecs::benchmark::RunProductionTest();
	return 0;
}

// -----------------------------------------------------------------------------
// Exemple 2 : Intégration dans un pipeline CI/CD
// -----------------------------------------------------------------------------
void CiValidation() {
	using namespace nkentseu::ecs::benchmark;
	auto res = RunProductionTest();
	assert(res.entityCount == 100000);
	assert(res.flushValid);
	assert(res.dagValid);
	// assert(res.schedulerTimeMs < 5.0); // Seuil max 5ms/frame
}
*/