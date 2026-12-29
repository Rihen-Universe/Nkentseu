// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkReflect.h
// =============================================================================
// Description :
//   Système de réflexion complet avec métadonnées extensibles.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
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
			 * @fn NkSameNames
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
			 * @enum NkFieldType
			 * @brief La nature d'un champ décrit par la réflexion de NKECS (primitif, mathématique, ECS, composé).
			 * @ingroup ECSReflection
			 */
			enum class NkFieldType : uint8 {
				// ── Primitifs ────────────────────────────────────────────────────────
				NK_FieldType_Unknown = 0,
				NK_FieldType_Bool = 1,
				NK_FieldType_Int_8 = 2,
				NK_FieldType_Int_16 = 3,
				NK_FieldType_Int_32 = 4,
				NK_FieldType_Int_64 = 5,
				NK_FieldType_U_Int_8 = 6,
				NK_FieldType_U_Int_16 = 7,
				NK_FieldType_U_Int_32 = 8,
				NK_FieldType_U_Int_64 = 9,
				NK_FieldType_Float_32 = 10,
				NK_FieldType_Float_64 = 11,
				NK_FieldType_String = 12,

				// ── Mathématiques ─────────────────────────────────────────────────────
				NK_FieldType_Vec2 = 20,
				NK_FieldType_Vec3 = 21,
				NK_FieldType_Vec4 = 22,
				NK_FieldType_Quat = 23,
				NK_FieldType_Mat4 = 24,

				// ── ECS ───────────────────────────────────────────────────────────────
				NK_FieldType_Entity_ID = 30,
				NK_FieldType_Component_ID = 31,
				NK_FieldType_Archetype_ID = 32,

				// ── Complexes ─────────────────────────────────────────────────────────
				NK_FieldType_Array = 40,  // Tableau d'éléments homogènes
				NK_FieldType_Object = 41, // Struct imbriquée avec ses propres FieldInfos
				NK_FieldType_Enum = 42,	  // Énumération nommée
				NK_FieldType_Flags = 43,  // Bitfield d'flags
			};

			// ============================================================================
			// 2. MÉTADONNÉES EXTENSIBLES (FLAGS 64-BITS)
			// ============================================================================
			/**
			 * @enum NkMetaFlag
			 * @brief Les drapeaux d'un champ (visibilité, sérialisation, édition, script, réseau, affichage),
			 *        un bit chacun, à combiner par `|` dans NkFieldInfo::metaFlags.
			 * @note Les bits 56 à 63 (NK_MetaFlag_User_0 à 7) sont laissés à l'utilisateur.
			 * @ingroup ECSReflection
			 */
			enum NkMetaFlag : uint64 {
				// ── Visibilité ───────────────────────────────────────────────────────
				NK_MetaFlag_Visible = 1ULL << 0,
				NK_MetaFlag_Hide_In_Editor = 1ULL << 1,
				NK_MetaFlag_Read_Only = 1ULL << 2,
				NK_MetaFlag_Advanced = 1ULL << 3,

				// ── Sérialisation ────────────────────────────────────────────────────
				NK_MetaFlag_Serialize = 1ULL << 4,
				NK_MetaFlag_No_Serialize = 1ULL << 5,
				NK_MetaFlag_Serialize_Default = 1ULL << 6,

				// ── Édition ──────────────────────────────────────────────────────────
				NK_MetaFlag_Edit_Anywhere = 1ULL << 8,
				NK_MetaFlag_Edit_Defaults_Only = 1ULL << 9,
				NK_MetaFlag_Edit_Fixed_Size = 1ULL << 10,
				NK_MetaFlag_No_Edit = 1ULL << 11,

				// ── Blueprint / Scripting ────────────────────────────────────────────
				NK_MetaFlag_Blueprint_Read_Write = 1ULL << 16,
				NK_MetaFlag_Blueprint_Read_Only = 1ULL << 17,
				NK_MetaFlag_Blueprint_Callable = 1ULL << 18,
				NK_MetaFlag_Blueprint_Pure = 1ULL << 19,

				// ── Réseau ───────────────────────────────────────────────────────────
				NK_MetaFlag_Replicated = 1ULL << 24,
				NK_MetaFlag_Rep_Notify = 1ULL << 25,
				NK_MetaFlag_Rep_Skip_Owner = 1ULL << 26,

				// ── UI / Affichage ───────────────────────────────────────────────────
				NK_MetaFlag_Range = 1ULL << 32,
				NK_MetaFlag_Password = 1ULL << 33,
				NK_MetaFlag_Multiline = 1ULL << 34,
				NK_MetaFlag_Color_Picker = 1ULL << 35,

				// ── Utilitaires ──────────────────────────────────────────────────────
				NK_MetaFlag_Instanced = 1ULL << 40,
				NK_MetaFlag_Transient = 1ULL << 41,
				NK_MetaFlag_Duplicate = 1ULL << 42,
				NK_MetaFlag_Never_Duplicate = 1ULL << 43,

				// ── Réservé utilisateur ──────────────────────────────────────────────
				NK_MetaFlag_User_0 = 1ULL << 56,
				NK_MetaFlag_User_1 = 1ULL << 57,
				NK_MetaFlag_User_2 = 1ULL << 58,
				NK_MetaFlag_User_3 = 1ULL << 59,
				NK_MetaFlag_User_4 = 1ULL << 60,
				NK_MetaFlag_User_5 = 1ULL << 61,
				NK_MetaFlag_User_6 = 1ULL << 62,
				NK_MetaFlag_User_7 = 1ULL << 63,
			};

			// ============================================================================
			// 3. NkFieldInfo — Description d'un champ avec métadonnées
			// ============================================================================
			/**
			 * @struct NkFieldInfo
			 * @brief La description d'un champ d'un composant : nom, nature, position, taille, drapeaux et
			 *        indications pour l'éditeur.
			 * @note Les chaînes ne sont pas copiées : elles doivent vivre tout le programme (littéraux).
			 * @ingroup ECSReflection
			 */
			struct NkFieldInfo {
					const char *name = "<field>";
					NkFieldType type = NkFieldType::NK_FieldType_Unknown;
					uint32 offset = 0; // offsetof dans la struct parente
					uint32 size = 0;   // sizeof du champ
					uint32 count = 1;  // nombre d'éléments (array)
					uint64 metaFlags = NK_MetaFlag_Visible | NK_MetaFlag_Edit_Anywhere | NK_MetaFlag_Serialize;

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
					 * @fn HasFlag
					 * @brief Vrai si le champ porte le drapeau donné.
					 * @param flag Drapeau cherché (un bit, ou plusieurs : vrai si l'un d'eux est mis).
					 * @return true si `metaFlags & flag` n'est pas nul.
					 */
					[[nodiscard]] bool HasFlag(NkMetaFlag flag) const noexcept {
						return (metaFlags & static_cast<uint64>(flag)) != 0;
					}

					/**
					 * @fn IsArray
					 * @brief Vrai si le champ est un tableau.
					 * @return true si count > 1 ou si sa nature est NkFieldType::Array.
					 */
					[[nodiscard]] bool IsArray() const noexcept {
						return count > 1 || type == NkFieldType::NK_FieldType_Array;
					}

					/**
					 * @fn IsEditable
					 * @brief Vrai si l'éditeur peut le modifier.
					 * @return true sauf avec NK_MetaFlag_Read_Only ou NK_MetaFlag_No_Edit.
					 */
					[[nodiscard]] bool IsEditable() const noexcept {
						return !HasFlag(NK_MetaFlag_Read_Only) && !HasFlag(NK_MetaFlag_No_Edit);
					}

					/**
					 * @fn IsSerializable
					 * @brief Vrai si le champ est écrit à la sérialisation.
					 * @return true avec NK_MetaFlag_Serialize et sans NK_MetaFlag_No_Serialize.
					 */
					[[nodiscard]] bool IsSerializable() const noexcept {
						return HasFlag(NK_MetaFlag_Serialize) && !HasFlag(NK_MetaFlag_No_Serialize);
					}
			};

			// ============================================================================
			// 4. NkTypeInfo — Informations de réflexion complètes pour un type
			// ============================================================================
			/**
			 * @struct NkTypeInfo
			 * @brief La réflexion complète d'un type de composant : nom, taille, champs, fonctions de cycle de
			 *        vie et de sérialisation.
			 * @note Exemples non compilés : Docs/exemples/Runtime/NKECS/a_compiler/NkReflect.md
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
					/**
					 * @typedef CtorFn
					 * @brief Construit une valeur par défaut à l'adresse donnée.
					 */
					using CtorFn = void (*)(void *);
					/**
					 * @typedef DtorFn
					 * @brief Détruit la valeur à l'adresse donnée.
					 */
					using DtorFn = void (*)(void *);
					/**
					 * @typedef CopyFn
					 * @brief Construit par copie : (destination, source).
					 */
					using CopyFn = void (*)(void *, const void *);
					/**
					 * @typedef MoveFn
					 * @brief Construit par déplacement : (destination, source).
					 */
					using MoveFn = void (*)(void *, void *);

					CtorFn defaultCtor = nullptr;
					DtorFn dtor = nullptr;
					CopyFn copyCtor = nullptr;
					MoveFn moveCtor = nullptr;

					// ── Sérialisation JSON ───────────────────────────────────────────────
					/**
					 * @typedef SerializeFn
					 * @brief Écrit la valeur en texte : (valeur, tampon, taille du tampon) ; rend false en cas d'échec.
					 */
					using SerializeFn = bool (*)(const void *, char *, uint32);
					/**
					 * @typedef DeserializeFn
					 * @brief Relit la valeur depuis un texte terminé par un zéro ; rend false en cas d'échec.
					 */
					using DeserializeFn = bool (*)(void *, const char *);

					SerializeFn serialize = nullptr;
					DeserializeFn deserialize = nullptr;

					// ── Helpers ──────────────────────────────────────────────────────────
					/**
					 * @fn FindField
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
					 * @fn HasField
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
			 * @class NkReflectRegistry
			 * @brief Le registre des réflexions de composants, rangées par numéro de composant.
			 * @note Pas de verrou : enregistrer au démarrage, avant que des fils lisent.
			 * @ingroup ECSReflection
			 */
			class NkReflectRegistry {
				public:
					/**
					 * @fn Global
					 * @brief Le registre unique du programme (variable statique locale).
					 * @return Référence sur le registre.
					 */
					[[nodiscard]] static NkReflectRegistry &Global() noexcept {
						static NkReflectRegistry instance;
						return instance;
					}

					/**
					 * @fn Register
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
					 * @fn Get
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
					 * @fn GetByName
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
					 * @fn ForEach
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
					 * @fn Count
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
	 ::nkentseu::ecs::reflect::NkFieldType::NK_FieldType_Unknown,                                                      \
	 static_cast<uint32>(offsetof(_T, FieldName)),                                                                     \
	 static_cast<uint32>(sizeof(_T::FieldName)),                                                                       \
	 1,                                                                                                                \
	 NK_MetaFlag_Visible | NK_MetaFlag_Edit_Anywhere | NK_MetaFlag_Serialize,                                          \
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
	 NK_MetaFlag_Visible | NK_MetaFlag_Edit_Anywhere | NK_MetaFlag_Serialize,                                          \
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
	 ::nkentseu::ecs::reflect::NkFieldType::NK_FieldType_Unknown,                                                      \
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
	 ::nkentseu::ecs::reflect::NkFieldType::NK_FieldType_Unknown,                                                      \
	 static_cast<uint32>(offsetof(_T, FieldName)),                                                                     \
	 static_cast<uint32>(sizeof(_T::FieldName[0])),                                                                    \
	 Count,                                                                                                            \
	 NK_MetaFlag_Visible | NK_MetaFlag_Edit_Fixed_Size | NK_MetaFlag_Serialize,                                        \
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

// Macro pour les propriétés avec métadonnées d'éditeur (drapeaux, catégorie, bulle, bornes)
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
// (24/12/2026, valeurs d'énumération) Chaque drapeau est nommé en entier : le collage `NkMeta_##Flag` ne peut pas
// écrire NK_MetaFlag_Edit_Anywhere à partir de EditAnywhere. Valeurs inchangées (banc : 0x101010100 pour les
// quatre, avant et après le renommage).
#define NK_META_PACK_FLAGS(...)                                                                                        \
	(NK_META_FLAG_IF(EditAnywhere, ::nkentseu::ecs::reflect::NK_MetaFlag_Edit_Anywhere, __VA_ARGS__) |                 \
	 NK_META_FLAG_IF(BlueprintReadWrite, ::nkentseu::ecs::reflect::NK_MetaFlag_Blueprint_Read_Write, __VA_ARGS__) |    \
	 NK_META_FLAG_IF(Replicated, ::nkentseu::ecs::reflect::NK_MetaFlag_Replicated, __VA_ARGS__) |                      \
	 NK_META_FLAG_IF(Range, ::nkentseu::ecs::reflect::NK_MetaFlag_Range, __VA_ARGS__) | 0)

// Helper pour conditionnellement ajouter un flag : Value est l'énumérateur NkMetaFlag posé si Flag est présent.
// Ancienne forme, gardée pour mémoire : (NK_META_HAS_ARG(Flag, __VA_ARGS__) ? static_cast<uint64>(NkMeta_##Flag) :
// 0ULL)
#define NK_META_FLAG_IF(Flag, Value, ...) (NK_META_HAS_ARG(Flag, __VA_ARGS__) ? static_cast<uint64>(Value) : 0ULL)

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
