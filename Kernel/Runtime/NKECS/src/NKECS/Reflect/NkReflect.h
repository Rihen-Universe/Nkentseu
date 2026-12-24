// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// FICHIER: NKECS/Reflect/NkReflect.h
// DESCRIPTION: Système de réflexion complet avec métadonnées extensibles.
// =============================================================================
#pragma once
#include "../NkECSDefines.h"
#include "../Core/NkTypeRegistry.h"
// (26/11/2026, ecs-std) <cstdint>, <cstring> et <functional> retirés : ce fichier n'emploie plus rien d'eux
// (gardés le matin par scripts-7 « à retirer avec le lot NkScheduler », fait). Étaient :
//   #include <cstdint>
//   #include <cstring>
//   #include <functional>
// (26/11/2026, scripts-7) <utility> retiré : les macros NK_FIELD* prennent la taille par sizeof(T::Champ) (opérande
// non évalué, C++11), plus par std::declval.

namespace nkentseu {
	namespace ecs {
		namespace reflect {

			/**
			 * @brief (scripts-7) Deux noms égaux (nul : jamais égal) ; remplace std::strcmp dans ce fichier.
			 * @param a Premier nom (chaîne terminée par un zéro).
			 * @param b Second nom.
			 * @return true si les deux sont non nuls et identiques octet par octet.
			 */
			[[nodiscard]] inline bool NkSameNames(const char *a, const char *b) noexcept {
				if (a == nullptr || b == nullptr) {
					return false;
				}
				while (*a != '\0' && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			// ============================================================================
			// 1. TYPES DE CHAMPS SUPPORTÉS
			// ============================================================================
			/**
			 * @brief La nature d'un champ décrit par la réflexion de NKECS (primitif, mathématique, ECS, composé).
			 * @ingroup ECSReflection
			 */
			enum class NkFieldType : uint8 {
				// ── Primitifs ────────────────────────────────────────────────────────
				Unknown = 0,
				Bool = 1,
				Int8 = 2,
				Int16 = 3,
				Int32 = 4,
				Int64 = 5,
				UInt8 = 6,
				UInt16 = 7,
				UInt32 = 8,
				UInt64 = 9,
				Float32 = 10,
				Float64 = 11,
				String = 12,

				// ── Mathématiques ─────────────────────────────────────────────────────
				Vec2 = 20,
				Vec3 = 21,
				Vec4 = 22,
				Quat = 23,
				Mat4 = 24,

				// ── ECS ───────────────────────────────────────────────────────────────
				EntityId = 30,
				ComponentId = 31,
				ArchetypeId = 32,

				// ── Complexes ─────────────────────────────────────────────────────────
				Array = 40,	 // Tableau d'éléments homogènes
				Object = 41, // Struct imbriquée avec ses propres FieldInfos
				Enum = 42,	 // Énumération nommée
				Flags = 43,	 // Bitfield d'flags
			};

			// ============================================================================
			// 2. MÉTADONNÉES EXTENSIBLES (FLAGS 64-BITS)
			// ============================================================================
			/**
			 * @brief Les drapeaux d'un champ (visibilité, sérialisation, édition, script, réseau, affichage),
			 *        un bit chacun, à combiner par `|` dans NkFieldInfo::metaFlags.
			 * @note Les bits 56 à 63 (NkMeta_User0 à 7) sont laissés à l'utilisateur.
			 * @ingroup ECSReflection
			 */
			enum NkMetaFlag : uint64 {
				// ── Visibilité ───────────────────────────────────────────────────────
				NkMeta_Visible = 1ULL << 0,
				NkMeta_HideInEditor = 1ULL << 1,
				NkMeta_ReadOnly = 1ULL << 2,
				NkMeta_Advanced = 1ULL << 3,

				// ── Sérialisation ────────────────────────────────────────────────────
				NkMeta_Serialize = 1ULL << 4,
				NkMeta_NoSerialize = 1ULL << 5,
				NkMeta_SerializeDefault = 1ULL << 6,

				// ── Édition ──────────────────────────────────────────────────────────
				NkMeta_EditAnywhere = 1ULL << 8,
				NkMeta_EditDefaultsOnly = 1ULL << 9,
				NkMeta_EditFixedSize = 1ULL << 10,
				NkMeta_NoEdit = 1ULL << 11,

				// ── Blueprint / Scripting ────────────────────────────────────────────
				NkMeta_BlueprintReadWrite = 1ULL << 16,
				NkMeta_BlueprintReadOnly = 1ULL << 17,
				NkMeta_BlueprintCallable = 1ULL << 18,
				NkMeta_BlueprintPure = 1ULL << 19,

				// ── Réseau ───────────────────────────────────────────────────────────
				NkMeta_Replicated = 1ULL << 24,
				NkMeta_RepNotify = 1ULL << 25,
				NkMeta_RepSkipOwner = 1ULL << 26,

				// ── UI / Affichage ───────────────────────────────────────────────────
				NkMeta_Range = 1ULL << 32,
				NkMeta_Password = 1ULL << 33,
				NkMeta_Multiline = 1ULL << 34,
				NkMeta_ColorPicker = 1ULL << 35,

				// ── Utilitaires ──────────────────────────────────────────────────────
				NkMeta_Instanced = 1ULL << 40,
				NkMeta_Transient = 1ULL << 41,
				NkMeta_Duplicate = 1ULL << 42,
				NkMeta_NeverDuplicate = 1ULL << 43,

				// ── Réservé utilisateur ──────────────────────────────────────────────
				NkMeta_User0 = 1ULL << 56,
				NkMeta_User1 = 1ULL << 57,
				NkMeta_User2 = 1ULL << 58,
				NkMeta_User3 = 1ULL << 59,
				NkMeta_User4 = 1ULL << 60,
				NkMeta_User5 = 1ULL << 61,
				NkMeta_User6 = 1ULL << 62,
				NkMeta_User7 = 1ULL << 63,
			};

			// ============================================================================
			// 3. NkFieldInfo — Description d'un champ avec métadonnées
			// ============================================================================
			/**
			 * @brief La description d'un champ d'un composant : nom, nature, position, taille, drapeaux et
			 *        indications pour l'éditeur.
			 * @note Les chaînes ne sont pas copiées : elles doivent vivre tout le programme (littéraux).
			 * @ingroup ECSReflection
			 */
			struct NkFieldInfo {
					const char *name = "<field>";
					NkFieldType type = NkFieldType::Unknown;
					uint32 offset = 0; // offsetof dans la struct parente
					uint32 size = 0;   // sizeof du champ
					uint32 count = 1;  // nombre d'éléments (array)
					uint64 metaFlags = NkMeta_Visible | NkMeta_EditAnywhere | NkMeta_Serialize;

					// ── Métadonnées éditeur ──────────────────────────────────────────────
					const char *category = nullptr;	   // Catégorie dans l'UI
					const char *tooltip = nullptr;	   // Texte d'aide au survol
					const char *displayName = nullptr; // Nom lisible dans l'UI
					float32 minValue = 0.f;			   // Pour sliders/ranges
					float32 maxValue = 1.f;
					const char *editCondition = nullptr; // Nom d'une propriété qui contrôle l'édition
					const char *replicates = nullptr;	 // Flags réseau

					// ── Sous-champs si type == Object ────────────────────────────────────
					const NkFieldInfo *nested = nullptr;
					uint32 nestedCount = 0;

					// ── Valeur par défaut (pour Reset) ───────────────────────────────────
					const void *defaultValue = nullptr;

					// ── Helpers ──────────────────────────────────────────────────────────
					/**
					 * @brief Vrai si le champ porte le drapeau donné.
					 * @param flag Drapeau cherché (un bit, ou plusieurs : vrai si l'un d'eux est mis).
					 * @return true si `metaFlags & flag` n'est pas nul.
					 */
					[[nodiscard]] bool HasFlag(NkMetaFlag flag) const noexcept {
						return (metaFlags & static_cast<uint64>(flag)) != 0;
					}

					/**
					 * @brief Vrai si le champ est un tableau.
					 * @return true si count > 1 ou si sa nature est NkFieldType::Array.
					 */
					[[nodiscard]] bool IsArray() const noexcept {
						return count > 1 || type == NkFieldType::Array;
					}

					/**
					 * @brief Vrai si l'éditeur peut le modifier.
					 * @return true sauf avec NkMeta_ReadOnly ou NkMeta_NoEdit.
					 */
					[[nodiscard]] bool IsEditable() const noexcept {
						return !HasFlag(NkMeta_ReadOnly) && !HasFlag(NkMeta_NoEdit);
					}

					/**
					 * @brief Vrai si le champ est écrit à la sérialisation.
					 * @return true avec NkMeta_Serialize et sans NkMeta_NoSerialize.
					 */
					[[nodiscard]] bool IsSerializable() const noexcept {
						return HasFlag(NkMeta_Serialize) && !HasFlag(NkMeta_NoSerialize);
					}
			};

			// ============================================================================
			// 4. NkTypeInfo — Informations de réflexion complètes pour un type
			// ============================================================================
			/**
			 * @brief La réflexion complète d'un type de composant : nom, taille, champs, fonctions de cycle de
			 *        vie et de sérialisation.
			 * @ingroup ECSReflection
			 */
			struct NkTypeInfo {
					NkComponentId componentId = kInvalidComponentId;
					const char *name = "<type>";
					uint32 size = 0;
					uint32 align = 1;
					const NkFieldInfo *fields = nullptr;
					uint32 fieldCount = 0;

					// ── Fonctions de cycle de vie ────────────────────────────────────────
					/** @brief Construit une valeur par défaut à l'adresse donnée. */
					using CtorFn = void (*)(void *);
					/** @brief Détruit la valeur à l'adresse donnée. */
					using DtorFn = void (*)(void *);
					/** @brief Construit par copie : (destination, source). */
					using CopyFn = void (*)(void *, const void *);
					/** @brief Construit par déplacement : (destination, source). */
					using MoveFn = void (*)(void *, void *);

					CtorFn defaultCtor = nullptr;
					DtorFn dtor = nullptr;
					CopyFn copyCtor = nullptr;
					MoveFn moveCtor = nullptr;

					// ── Sérialisation JSON ───────────────────────────────────────────────
					/** @brief Écrit la valeur en texte : (valeur, tampon, taille du tampon) ; rend false en cas d'échec. */
					using SerializeFn = bool (*)(const void *, char *, uint32);
					/** @brief Relit la valeur depuis un texte terminé par un zéro ; rend false en cas d'échec. */
					using DeserializeFn = bool (*)(void *, const char *);

					SerializeFn serialize = nullptr;
					DeserializeFn deserialize = nullptr;

					// ── Helpers ──────────────────────────────────────────────────────────
					/**
					 * @brief Cherche un champ par son nom.
					 * @param name Nom exact du champ.
					 * @return Le premier champ de ce nom, ou nullptr.
					 */
					[[nodiscard]] const NkFieldInfo *FindField(const char *name) const noexcept {
						for (uint32 i = 0; i < fieldCount; ++i) {
							if (NkSameNames(fields[i].name, name)) {
								return &fields[i];
							}
						}
						return nullptr;
					}

					/**
					 * @brief Vrai si le type a un champ de ce nom.
					 * @param name Nom exact du champ.
					 * @return FindField(name) != nullptr.
					 */
					[[nodiscard]] bool HasField(const char *name) const noexcept {
						return FindField(name) != nullptr;
					}
			};

			// ============================================================================
			// 5. NkReflectRegistry — Registre global des types réfléchis
			// ============================================================================
			/**
			 * @brief Le registre des réflexions de composants, rangées par numéro de composant.
			 * @note Pas de verrou : enregistrer au démarrage, avant que des fils lisent.
			 * @ingroup ECSReflection
			 */
			class NkReflectRegistry {
				public:
					/**
					 * @brief Le registre unique du programme (variable statique locale).
					 * @return Référence sur le registre.
					 */
					[[nodiscard]] static NkReflectRegistry &Global() noexcept {
						static NkReflectRegistry instance;
						return instance;
					}

					/**
					 * @brief Range (ou remplace) la réflexion d'un type à la case de son componentId.
					 * @param info Réflexion copiée ; ignorée si componentId >= kMaxComponentTypes.
					 */
					void Register(const NkTypeInfo &info) noexcept {
						if (info.componentId >= kMaxComponentTypes) {
							return;
						}
						mTypes[info.componentId] = info;
						if (info.componentId >= mCount) {
							mCount = info.componentId + 1;
						}
					}

					/**
					 * @brief La réflexion rangée pour un numéro de composant.
					 * @param id Numéro de composant.
					 * @return La case, ou nullptr si `id` dépasse la plus haute case remplie. Une case jamais
					 *         remplie mais en dessous porte le nom "<type>".
					 */
					[[nodiscard]] const NkTypeInfo *Get(NkComponentId id) const noexcept {
						if (id >= mCount) {
							return nullptr;
						}
						return &mTypes[id];
					}

					/**
					 * @brief Cherche une réflexion par le nom du type (recherche linéaire).
					 * @param name Nom exact du type.
					 * @return La première réflexion de ce nom, ou nullptr.
					 */
					[[nodiscard]] const NkTypeInfo *GetByName(const char *name) const noexcept {
						for (uint32 i = 0; i < mCount; ++i) {
							if (NkSameNames(mTypes[i].name, name)) {
								return &mTypes[i];
							}
						}
						return nullptr;
					}

					/**
					 * @brief Appelle fn sur chaque case de 0 à Count() - 1 dont le nom n'est pas nul.
					 * @param fn Appelable `void(const NkTypeInfo &)`.
					 * @note Les cases jamais remplies ont le nom "<type>" : elles sont aussi passées.
					 */
					template <typename Fn> void ForEach(Fn &&fn) const noexcept {
						for (uint32 i = 0; i < mCount; ++i) {
							if (mTypes[i].name) {
								fn(mTypes[i]);
							}
						}
					}

					/**
					 * @brief Le nombre de cases utiles : le plus haut componentId rangé, plus un.
					 * @return Ce nombre.
					 */
					[[nodiscard]] uint32 Count() const noexcept {
						return mCount;
					}

				private:
					static constexpr uint32 kMaxTypes = 512u;
					NkTypeInfo mTypes[kMaxTypes] = {};
					uint32 mCount = 0;
			};

// ============================================================================
// 6. MACROS DE DÉCLARATION DE RÉFLEXION
// ============================================================================

// Macro principale pour déclarer un type réflexif
#define NK_REFLECT_BEGIN(Type)                                                                                         \
	namespace {                                                                                                        \
		struct _NkReflectReg_##Type {                                                                                  \
				_NkReflectReg_##Type() noexcept {                                                                      \
					using _T = Type;                                                                                   \
					static constexpr ::nkentseu::ecs::reflect::NkFieldInfo _fields[] = {
// Déclare un champ avec métadonnées par défaut
#define NK_FIELD(FieldName)                                                                                            \
	{#FieldName,                                                                                                       \
	 ::nkentseu::ecs::reflect::NkFieldType::Unknown,                                                                   \
	 static_cast<uint32>(offsetof(_T, FieldName)),                                                                     \
	 static_cast<uint32>(sizeof(_T::FieldName)),                                                                       \
	 1,                                                                                                                \
	 NkMeta_Visible | NkMeta_EditAnywhere | NkMeta_Serialize,                                                          \
	 nullptr,                                                                                                          \
	 nullptr,                                                                                                          \
	 nullptr,                                                                                                          \
	 0.f,                                                                                                              \
	 1.f,                                                                                                              \
	 nullptr,                                                                                                          \
	 nullptr,                                                                                                          \
	 nullptr,                                                                                                          \
	 0,                                                                                                                \
	 nullptr},

// Déclare un champ avec type explicite
#define NK_FIELD_EX(FieldName, FieldType)                                                                              \
	{#FieldName,                                                                                                       \
	 FieldType,                                                                                                        \
	 static_cast<uint32>(offsetof(_T, FieldName)),                                                                     \
	 static_cast<uint32>(sizeof(_T::FieldName)),                                                                       \
	 1,                                                                                                                \
	 NkMeta_Visible | NkMeta_EditAnywhere | NkMeta_Serialize,                                                          \
	 nullptr,                                                                                                          \
	 nullptr,                                                                                                          \
	 nullptr,                                                                                                          \
	 0.f,                                                                                                              \
	 1.f,                                                                                                              \
	 nullptr,                                                                                                          \
	 nullptr,                                                                                                          \
	 nullptr,                                                                                                          \
	 0,                                                                                                                \
	 nullptr},

// Déclare un champ avec métadonnées personnalisées
#define NK_FIELD_META(FieldName, MetaFlags, Category, Tooltip, Min, Max)                                               \
	{#FieldName,                                                                                                       \
	 ::nkentseu::ecs::reflect::NkFieldType::Unknown,                                                                   \
	 static_cast<uint32>(offsetof(_T, FieldName)),                                                                     \
	 static_cast<uint32>(sizeof(_T::FieldName)),                                                                       \
	 1,                                                                                                                \
	 MetaFlags,                                                                                                        \
	 Category,                                                                                                         \
	 Tooltip,                                                                                                          \
	 nullptr,                                                                                                          \
	 Min,                                                                                                              \
	 Max,                                                                                                              \
	 nullptr,                                                                                                          \
	 nullptr,                                                                                                          \
	 nullptr,                                                                                                          \
	 0,                                                                                                                \
	 nullptr},

// Déclare un tableau
#define NK_ARRAY(FieldName, Count)                                                                                     \
	{#FieldName,                                                                                                       \
	 ::nkentseu::ecs::reflect::NkFieldType::Unknown,                                                                   \
	 static_cast<uint32>(offsetof(_T, FieldName)),                                                                     \
	 static_cast<uint32>(sizeof(_T::FieldName[0])),                                                                    \
	 Count,                                                                                                            \
	 NkMeta_Visible | NkMeta_EditFixedSize | NkMeta_Serialize,                                                         \
	 nullptr,                                                                                                          \
	 nullptr,                                                                                                          \
	 nullptr,                                                                                                          \
	 0.f,                                                                                                              \
	 1.f,                                                                                                              \
	 nullptr,                                                                                                          \
	 nullptr,                                                                                                          \
	 nullptr,                                                                                                          \
	 0,                                                                                                                \
	 nullptr},

// Fin de la déclaration et enregistrement.
// NB : prend le nom du Type (corrige le bug ou #Type/##Type n'avaient pas
// de parametre dans l'ancienne signature NK_REFLECT_END() sans argument).
#define NK_REFLECT_END(Type)                                                                                           \
	}                                                                                                                  \
	;                                                                                                                  \
	::nkentseu::ecs::reflect::NkTypeInfo info{};                                                                       \
	info.componentId = ::nkentseu::ecs::NkIdOf<_T>();                                                                  \
	info.name = #Type;                                                                                                 \
	info.size = static_cast<uint32>(sizeof(_T));                                                                       \
	info.align = alignof(_T);                                                                                          \
	info.fields = _fields;                                                                                             \
	info.fieldCount = static_cast<uint32>(sizeof(_fields) / sizeof(_fields[0]));                                       \
	::nkentseu::ecs::reflect::NkReflectRegistry::Global().Register(info);                                              \
	}                                                                                                                  \
	}                                                                                                                  \
	_sNkReflectReg_##Type;                                                                                             \
	}

// Macro pour les propriétés style Unreal/Unity
#define NK_PROPERTY(FieldName, ...)                                                                                    \
	NK_FIELD_META(FieldName, NK_META_PACK_FLAGS(__VA_ARGS__), NK_META_EXTRACT_CATEGORY(__VA_ARGS__),                   \
				  NK_META_EXTRACT_TOOLTIP(__VA_ARGS__), NK_META_EXTRACT_MIN(__VA_ARGS__),                              \
				  NK_META_EXTRACT_MAX(__VA_ARGS__))

// Helpers pour extraire les arguments nommés (simplifiés)
#define NK_META_EXTRACT_CATEGORY(...) NK_META_FIND_ARG(Category, __VA_ARGS__, nullptr)
#define NK_META_EXTRACT_TOOLTIP(...) NK_META_FIND_ARG(Tooltip, __VA_ARGS__, nullptr)
#define NK_META_EXTRACT_MIN(...) NK_META_FIND_ARG(Min, __VA_ARGS__, 0.f)
#define NK_META_EXTRACT_MAX(...) NK_META_FIND_ARG(Max, __VA_ARGS__, 1.f)

// Pack des flags depuis les arguments
#define NK_META_PACK_FLAGS(...)                                                                                        \
	(NK_META_FLAG_IF(EditAnywhere, __VA_ARGS__) | NK_META_FLAG_IF(BlueprintReadWrite, __VA_ARGS__) |                   \
	 NK_META_FLAG_IF(Replicated, __VA_ARGS__) | NK_META_FLAG_IF(Range, __VA_ARGS__) | 0)

// Helper pour conditionnellement ajouter un flag
#define NK_META_FLAG_IF(Flag, ...) (NK_META_HAS_ARG(Flag, __VA_ARGS__) ? static_cast<uint64>(NkMeta_##Flag) : 0ULL)

// Vérifie si un argument nommé est présent (simplifié)
#define NK_META_HAS_ARG(Arg, ...) NK_META_CHECK_HELPER(NK_META_CAT(NK_META_ARG_, Arg), __VA_ARGS__, 0, 0)

#define NK_META_CHECK_HELPER(x, y, z, ...) z
#define NK_META_CAT(a, b) NK_META_CAT_IMPL(a, b)
#define NK_META_CAT_IMPL(a, b) a##_##b
#define NK_META_ARG_EditAnywhere 1
#define NK_META_ARG_BlueprintReadWrite 1
#define NK_META_ARG_Replicated 1
#define NK_META_ARG_Range 1
#define NK_META_ARG_Category 1
#define NK_META_ARG_Tooltip 1
#define NK_META_ARG_Min 1
#define NK_META_ARG_Max 1

// Trouve la valeur d'un argument nommé (simplifié - retourne la valeur par défaut)
#define NK_META_FIND_ARG(Arg, Default, ...) Default

		} // namespace reflect
	} // namespace ecs
} // namespace nkentseu

// =============================================================================
// EXEMPLES D'UTILISATION DE NKREFLECT.H
// =============================================================================

/*
// -----------------------------------------------------------------------------
// Exemple 1 : Déclaration simple d'un composant réflexif
// -----------------------------------------------------------------------------
struct PlayerStats {
	float32 health = 100.f;
	float32 mana = 50.f;
	int32   level = 1;
};

NK_COMPONENT(PlayerStats)

NK_REFLECT_BEGIN(PlayerStats)
	NK_FIELD_META(health,
				  NkMeta_Range | NkMeta_EditAnywhere | NkMeta_Serialize,
				  "Stats", "Points de vie du joueur", 0.f, 1000.f)
	NK_FIELD_META(mana,
				  NkMeta_Range | NkMeta_EditAnywhere | NkMeta_Serialize,
				  "Stats", "Points de mana du joueur", 0.f, 500.f)
	NK_FIELD_META(level,
				  NkMeta_EditDefaultsOnly | NkMeta_ReadOnly,
				  "Stats", "Niveau du personnage (lecture seule)", 1, 100)
NK_REFLECT_END()

// -----------------------------------------------------------------------------
// Exemple 2 : Utilisation du registre pour introspection
// -----------------------------------------------------------------------------
void Exemple_Introspection() {
	using namespace nkentseu::ecs::reflect;

	const NkTypeInfo* info = NkReflectRegistry::Global().Get(NkIdOf<PlayerStats>());
	if (info) {
		printf("Type: %s, Size: %u bytes, Fields: %u\n",
			   info->name, info->size, info->fieldCount);

		for (uint32 i = 0; i < info->fieldCount; ++i) {
			const NkFieldInfo& field = info->fields[i];
			printf("  - %s: offset=%u, size=%u, flags=0x%llx\n",
				   field.name, field.offset, field.size, field.metaFlags);

			if (field.HasFlag(NkMeta_Range)) {
				printf("    Range: [%.1f, %.1f]\n", field.minValue, field.maxValue);
			}
		}
	}
}

// -----------------------------------------------------------------------------
// Exemple 3 : Accès aux métadonnées pour générer une UI d'éditeur
// -----------------------------------------------------------------------------
void Exemple_EditeurUI() {
	using namespace nkentseu::ecs::reflect;

	const NkTypeInfo* info = NkReflectRegistry::Global().GetByName("PlayerStats");
	if (!info) return;

	for (uint32 i = 0; i < info->fieldCount; ++i) {
		const NkFieldInfo& field = info->fields[i];

		// Ignorer les champs cachés
		if (field.HasFlag(NkMeta_HideInEditor)) {
			continue;
		}

		// Afficher la catégorie
		if (NkSameNames(field.category, "Stats")) {
			printf("=== %s ===\n", field.category);
		}

		// Afficher le champ avec tooltip
		printf("%s", field.displayName ? field.displayName : field.name);
		if (field.tooltip) {
			printf(" [? %s]", field.tooltip);
		}
		printf("\n");

		// Afficher un slider si c'est un range
		if (field.HasFlag(NkMeta_Range)) {
			printf("  Slider: %.1f -> %.1f\n", field.minValue, field.maxValue);
		}

		// Afficher comme readonly si nécessaire
		if (field.HasFlag(NkMeta_ReadOnly)) {
			printf("  [Lecture seule]\n");
		}
	}
}
*/