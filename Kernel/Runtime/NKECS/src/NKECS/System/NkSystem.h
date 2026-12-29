// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkSystem.h
// =============================================================================
// Description :
//   La classe de base des systèmes (NkSystem), leur description (NkSystemDesc)
//   et leurs phases (NkSystemGroup).
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================
/**
 * @file NkSystem.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La classe de base des systèmes (NkSystem), leur description (NkSystemDesc) et leurs phases
 *        (NkSystemGroup).
 * @ingroup ECSSystems
 * @note Exemple compilé : Docs/exemples/Runtime/NKECS/systemes.cpp. Exemples non compilés :
 *       Docs/exemples/Runtime/NKECS/a_compiler/NkSystem.md
 */
// =============================================================================
// System/NkSystem.h
// =============================================================================
// Définition de la classe de base pour les systèmes ECS et de leur descripteur.
//
// Un système est une unité de logique qui s'exécute à chaque frame (ou à
// intervalle fixe). Il déclare explicitement quels composants il lit et écrit,
// ce qui permet au `NkScheduler` de :
//   - Détecter les conflits d'accès concurrents (race conditions).
//   - Construire un graphe de dépendances (DAG) pour l'exécution.
//   - Paralléliser les systèmes indépendants (job system).
//
// Chaque système appartient à un groupe d'exécution (NK_SystemGroup_Pre_Update, NK_SystemGroup_Update, etc.)
// et peut déclarer des dépendances explicites envers d'autres systèmes.
// =============================================================================

#pragma once

#include "NKECS/NkECSDefines.h"
#include "NKECS/Core/NkTypeRegistry.h"
#include "NKCore/NkTraits.h" // traits::NkMove (NkLambdaSystem)
// (26/11/2026, ecs-std) Le lot std:: : <functional>, <string>, <vector> et <typeindex> retirés. std::function ->
// NkFunction, std::vector<std::type_index> -> NkVector<NkSystemTypeId> (une empreinte de type, plus bas),
// std::remove_const_t -> traits::NkRemoveConst_t. Témoins : Engine/Noge/tests/test_ordonnanceur_sans_std.cpp.
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/Functional/NkFunction.h"
#include "NKPlatform/NkCompilerDetect.h" // NKENTSEU_FUNCTION_NAME (l'empreinte de type)

namespace nkentseu {
	namespace ecs {

		// ---------------------------------------------------------------------
		// Déclaration anticipée de NkWorld
		// ---------------------------------------------------------------------
		class NkWorld;

		// =====================================================================
		// NkSystemTypeId (26/11/2026, ecs-std) — l'identité d'un type de système, sans std::type_index
		// =====================================================================
		// L'empreinte FNV-1a de la signature de NkSystemTypeKey<T>, qui nomme T en toutes lettres : la même
		// valeur dans tous les modules (un exécutable et ses DLL de script), comme std::type_index, dont la
		// comparaison se fait par le nom sous Windows. Limite écrite : deux types de même nom dans deux espaces
		// de noms ANONYMES de deux unités de compilation ont la même empreinte (l'ancien type_index les
		// distinguait) ; cela ne compte que s'ils vivent dans le même ordonnanceur et servent à After<> ou à
		// SetEnabled<>. Les const et volatile sont retirés, comme typeid le faisait.
		/**
		 * @typedef NkSystemTypeId
		 * @brief L'identité d'un type de système : une empreinte de 64 bits de son nom complet.
		 * @note Même valeur dans l'exécutable et ses DLL. Deux types de même nom dans deux espaces de noms
		 *       anonymes ont la même empreinte (voir le commentaire au-dessus).
		 */
		using NkSystemTypeId = uint64;

		namespace detail {
			template <typename T> [[nodiscard]] inline NkSystemTypeId NkSystemTypeKeyRaw() noexcept {
				static const NkSystemTypeId sKey = FNV1a(NKENTSEU_FUNCTION_NAME);
				return sKey;
			}
		} // namespace detail

		/**
		 * @fn NkSystemTypeKey
		 * @brief L'empreinte du type de système T, const et volatile retirés (calculée une fois).
		 * @tparam T Type de système.
		 * @return Son NkSystemTypeId, utilisé par After<T>() et NkScheduler::SetEnabled<T>().
		 */
		template <typename T> [[nodiscard]] inline NkSystemTypeId NkSystemTypeKey() noexcept {
			return detail::NkSystemTypeKeyRaw<traits::NkRemoveCV_t<T>>();
		}

		// =====================================================================
		// NkSystemGroup
		// =====================================================================
		/**
		 * @enum NkSystemGroup
		 * @brief La phase de l'image où tourne un système.
		 * @note NkScheduler::Run enchaîne NK_SystemGroup_Pre_Update, NK_SystemGroup_Update,
		 *       NK_SystemGroup_Post_Update puis NK_SystemGroup_Render ; NK_SystemGroup_Fixed_Update ne tourne que
		 *       dans NkScheduler::RunFixed, que la boucle de jeu appelle à pas fixe.
		 * @ingroup ECSSystems
		 */
		enum class NkSystemGroup : uint8 {
			NK_SystemGroup_Pre_Update = 0,	 // Avant la logique principale (ex: traitement des entrées)
			NK_SystemGroup_Update = 1,		 // Logique de jeu principale (déplacement, IA, etc.)
			NK_SystemGroup_Post_Update = 2,	 // Après Update (ex: caméra, préparation du rendu)
			NK_SystemGroup_Fixed_Update = 3, // Physique à taux fixe (indépendant du delta time)
			NK_SystemGroup_Render = 4,		 // Préparation des commandes de rendu
			NK_SystemGroup_Count			 // Nombre total de groupes (utilitaire)
		};

		// =====================================================================
		// NkSystemDesc
		// =====================================================================
		/**
		 * @struct NkSystemDesc
		 * @brief La description d'un système : ce qu'il lit et écrit, son groupe, sa priorité, ses dépendances.
		 *
		 * L'ordonnanceur s'en sert pour ordonner les systèmes d'un groupe et décider lesquels peuvent
		 * tourner en même temps. Les méthodes se chaînent : `NkSystemDesc{}.Reads<A>().Writes<B>()`.
		 * @ingroup ECSSystems
		 */
		struct NkSystemDesc {
				// --- Masques de composants ---
				NkComponentMask readMask;	 // Composants lus (accès en lecture seule)
				NkComponentMask writeMask;	 // Composants écrits (accès en écriture)
				NkComponentMask excludeMask; // Composants exclus des requêtes internes (optimisation)

				// --- Ordonnancement ---
				NkSystemGroup group = NkSystemGroup::NK_SystemGroup_Update; // Groupe d'appartenance
				bool runInParallel = true;		// Peut s'exécuter en parallèle si pas de conflit
				float32 priority = 0.0f;		// Priorité au sein du groupe (plus petit = plus tôt)
				const char *name = "<unnamed>"; // Nom du système (débogage)

				// --- Dépendances explicites ---
				NkVector<NkSystemTypeId> afterTypes; // Types de systèmes à exécuter avant celui-ci (ecs-std : était
													 // std::vector<std::type_index>)

				// -----------------------------------------------------------------
				// Méthodes de configuration (fluent API)
				// -----------------------------------------------------------------

				/**
				 * @fn Reads
				 * @brief Déclare que le système lit le composant T.
				 * @tparam T Composant (const ignoré).
				 * @return Cette description, pour enchaîner.
				 */
				template <typename T> NkSystemDesc &Reads() noexcept {
					readMask.Set(NkIdOf<traits::NkRemoveConst_t<T>>());
					return *this;
				}

				/**
				 * @fn Writes
				 * @brief Déclare que le système écrit le composant T (et donc le lit aussi).
				 * @tparam T Composant (const ignoré).
				 * @return Cette description, pour enchaîner.
				 */
				template <typename T> NkSystemDesc &Writes() noexcept {
					writeMask.Set(NkIdOf<traits::NkRemoveConst_t<T>>());
					readMask.Set(NkIdOf<traits::NkRemoveConst_t<T>>()); // write implique read
					return *this;
				}

				/**
				 * @fn Excludes
				 * @brief Note le composant T dans le masque d'exclusion du système.
				 * @tparam T Composant (const ignoré).
				 * @return Cette description, pour enchaîner.
				 * @note Le masque est une donnée pour le système ; l'ordonnanceur ne s'en sert pas pour ordonner.
				 */
				template <typename T> NkSystemDesc &Excludes() noexcept {
					excludeMask.Set(NkIdOf<traits::NkRemoveConst_t<T>>());
					return *this;
				}

				// (ecs-std) était afterTypes.push_back(std::type_index(typeid(OtherSystem)))
				/**
				 * @fn After
				 * @brief Déclare que ce système tourne après le système de type OtherSystem (même groupe).
				 * @tparam OtherSystem Type du système à attendre.
				 * @return Cette description, pour enchaîner.
				 */
				template <typename OtherSystem> NkSystemDesc &After() noexcept {
					afterTypes.PushBack(NkSystemTypeKey<OtherSystem>());
					return *this;
				}

				/**
				 * @fn InGroup
				 * @brief Choisit la phase de l'image où le système tourne.
				 * @param g Groupe (Update par défaut).
				 * @return Cette description, pour enchaîner.
				 */
				NkSystemDesc &InGroup(NkSystemGroup g) noexcept {
					group = g;
					return *this;
				}

				/**
				 * @fn WithPriority
				 * @brief Fixe la priorité dans le groupe : la plus petite passe d'abord, à dépendances égales.
				 * @param p Priorité (0 par défaut).
				 * @return Cette description, pour enchaîner.
				 */
				NkSystemDesc &WithPriority(float32 p) noexcept {
					priority = p;
					return *this;
				}

				/**
				 * @fn Sequential
				 * @brief Interdit au système de tourner sur un fil de travail : il tourne sur le fil principal.
				 * @return Cette description, pour enchaîner.
				 */
				NkSystemDesc &Sequential() noexcept {
					runInParallel = false;
					return *this;
				}

				/**
				 * @fn Named
				 * @brief Donne un nom au système, pour les journaux et le débogage.
				 * @param n Chaîne qui doit vivre aussi longtemps que la description (non copiée).
				 * @return Cette description, pour enchaîner.
				 */
				NkSystemDesc &Named(const char *n) noexcept {
					name = n;
					return *this;
				}

				// -----------------------------------------------------------------
				// Détection de conflit avec un autre descripteur
				// -----------------------------------------------------------------
				/**
				 * @fn ConflictsWith
				 * @brief Vrai si les deux systèmes ne peuvent pas tourner en même temps : l'un écrit un
				 *        composant que l'autre lit ou écrit.
				 * @param other Description de l'autre système.
				 * @return true en cas de conflit ; l'ordonnanceur les met alors dans des vagues différentes.
				 */
				[[nodiscard]] bool ConflictsWith(const NkSystemDesc &other) const noexcept {
					for (uint32 w = 0; w < NkComponentMask::kWords; ++w) {
						// write vs read
						if (writeMask.words[w] & other.readMask.words[w]) {
							return true;
						}
						// write vs write
						if (writeMask.words[w] & other.writeMask.words[w]) {
							return true;
						}
						// read vs write
						if (readMask.words[w] & other.writeMask.words[w]) {
							return true;
						}
					}
					return false;
				}
		};

		// =====================================================================
		// NkSystem
		// =====================================================================
		/**
		 * @class NkSystem
		 * @brief La classe de base d'un système : une logique qui tourne à chaque image sur le monde.
		 *
		 * Un système dérivé écrit Describe() (ce qu'il lit et écrit, son groupe) et Execute() (son travail).
		 * Il s'enregistre par NkScheduler::AddSystem<T>(), qui le possède.
		 * @note Un système parallèle peut tourner sur un fil de travail : il ne change pas la structure du
		 *       monde directement (passer par les commandes différées).
		 * @ingroup ECSSystems
		 */
		class NkSystem {
			public:
				virtual ~NkSystem() noexcept = default;

				/**
				 * @fn Describe
				 * @brief La description du système, lue une fois à son enregistrement.
				 * @return Sa NkSystemDesc (accès, groupe, priorité, dépendances).
				 */
				[[nodiscard]] virtual NkSystemDesc Describe() const = 0;

				/**
				 * @fn Execute
				 * @brief Le travail du système, appelé une fois par passage de son groupe s'il est actif.
				 * @param world Monde sur lequel il travaille.
				 * @param dt    Durée de l'image (ou du pas fixe), en secondes.
				 */
				virtual void Execute(NkWorld &world, float32 dt) = 0;

				/**
				 * @fn OnCreate
				 * @brief Appelé une fois à l'initialisation de l'ordonnanceur (ou à l'ajout, s'il est
				 *        déjà initialisé), que le système soit actif ou non. Ne fait rien par défaut.
				 */
				virtual void OnCreate(NkWorld & /*world*/) noexcept {
				}

				/**
				 * @fn OnDestroy
				 * @brief Appelé une fois par NkScheduler::Shutdown. Ne fait rien par défaut.
				 */
				virtual void OnDestroy(NkWorld & /*world*/) noexcept {
				}

				/**
				 * @fn OnEnable
				 * @brief Appelé quand SetEnabled(true) réactive le système. Ne fait rien par défaut.
				 */
				virtual void OnEnable() noexcept {
				}

				/**
				 * @fn OnDisable
				 * @brief Appelé quand SetEnabled(false) coupe le système. Ne fait rien par défaut.
				 */
				virtual void OnDisable() noexcept {
				}

				/**
				 * @fn IsEnabled
				 * @brief Vrai si le système tourne (actif par défaut).
				 * @return L'état actif.
				 */
				[[nodiscard]] bool IsEnabled() const noexcept {
					return mEnabled;
				}

				// (25/11/2026, scripts-2) Prévient le système d'un CHANGEMENT d'état (OnEnable / OnDisable),
				// comme OnStartRunning / OnStopRunning d'Unity. Avant : OnEnable et OnDisable n'étaient
				// appelés nulle part (banc Engine/Noge/tests/test_angelscript_banc_commun.cpp, s1).
				/**
				 * @fn SetEnabled
				 * @brief Active ou coupe le système ; OnEnable ou OnDisable n'est appelé que si l'état change.
				 * @param enabled true pour l'activer, false pour le couper.
				 */
				void SetEnabled(bool enabled) noexcept {
					if (enabled == mEnabled) {
						return;
					}
					mEnabled = enabled;
					if (enabled) {
						OnEnable();
					} else {
						OnDisable();
					}
				}

			protected:
				bool mEnabled = true; // Le système est-il actif ?
		};

// ---------------------------------------------------------------------
// Macro NK_SYSTEM
// ---------------------------------------------------------------------
// Optionnelle, peut être placée après la définition d'un système pour
// améliorer la lisibilité. Aucun effet sur le code.
#define NK_SYSTEM(Type) /* no-op */

		// =====================================================================
		// NkLambdaSystem
		// =====================================================================
		/**
		 * @class NkLambdaSystem
		 * @brief Un système fait d'une description et d'une fonction, sans classe à écrire.
		 * @note Créé par NkScheduler::AddLambda.
		 * @ingroup ECSSystems
		 */
		class NkLambdaSystem final : public NkSystem {
			public:
				/**
				 * @typedef ExecFn
				 * @brief La fonction exécutée : `void(NkWorld &world, float32 dt)`.
				 */
				using ExecFn = NkFunction<void(NkWorld &, float32)>; // (ecs-std) était std::function

				// Constructeur prenant un descripteur et une fonction.
				// (25/11/2026) traits::NkMove au lieu de std::move (règle : zéro std::) ; banc
				// Engine/Noge/tests/test_cycle_de_vie.cpp, c14 (la lambda tourne une fois par Run).
				NkLambdaSystem(NkSystemDesc desc, ExecFn fn) noexcept
					: mDesc(traits::NkMove(desc)), mFn(traits::NkMove(fn)) {
				}

				// Implémentation de l'interface NkSystem.
				NkSystemDesc Describe() const override {
					return mDesc;
				}

				void Execute(NkWorld &world, float32 dt) override {
					if (mFn) {
						mFn(world, dt);
					}
				}

			private:
				NkSystemDesc mDesc; // Descripteur du système
				ExecFn mFn;			// Fonction à exécuter
		};

	} // namespace ecs
} // namespace nkentseu
