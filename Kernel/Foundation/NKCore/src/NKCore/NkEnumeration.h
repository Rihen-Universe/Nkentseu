// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkEnumeration.h
// =============================================================================
// Description :
//   Wrapper type-safe pour énumérations avec conversion string et opérations bitwise.
//
// Caractéristiques :
//  - Classe template NkEnumeration<EnumType, BaseType> pour encapsulation type-safe
//  - Opérateurs bitwise (|, &, |=, &=) pour enums de type flags
//  - Conversions implicites vers BaseType et EnumType sous-jacents
//  - Méthode ToString() personnalisable via macros pour débogage
//  - Méthode HasFlag() pour test de présence de flag dans enum combiné
//  - Macros utilitaires : NK_ENUM_TO_STRING_* pour génération de ToString()
//  - Macro NkEnumeration() pour définition concise d'enum avec helpers
//  - NKENTSEU_API n'étant défini nulle part, la macro NkEnumeration() ne l'emploie pas
//
// Intégration :
//  - Aucune bibliothèque standard : le texte rendu est un NkEnumText (tampon fixe), les types viennent de NkTypes.h
//  - Compatible C++11+ avec support constexpr partiel
//  - Peut être étendu avec NkTraits.h pour SFINAE/enable_if avancés
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NkEnumeration.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief NkEnumeration : une énumération typée, avec ses comparaisons, ses drapeaux et sa conversion en texte.
 * @ingroup CoreModule
 * @note Exemple compilé : Docs/exemples/Foundation/NKCore/enumeration.cpp (les fragments de
 * a_compiler/NkEnumeration.md)
 * @note Exemples non compilés : Docs/exemples/Foundation/NKCore/a_compiler/NkEnumeration.md (trace des fragments)
 */

#pragma once

#ifndef NKENTSEU_CORE_NKENUMERATION_H_INCLUDED
#define NKENTSEU_CORE_NKENUMERATION_H_INCLUDED

// -------------------------------------------------------------------------
// SECTION 1 : EN-TÊTES ET DÉPENDANCES
// -------------------------------------------------------------------------
// Inclusion des en-têtes standards nécessaires.

// Aucun en-tête de la bibliothèque standard : les types viennent de NKCore. NkString (NKContainers) dépend de NKCore :
// il ne peut pas servir ici sans créer un cycle ; le texte d'une énumération est donc un petit tampon fixe, NkEnumText.
#include "NKCore/NkTypes.h"

// Inclusion optionnelle des traits NKCore si disponibles pour NkEnableIf_t, etc.
// #include "NKCore/NkTraits.h"

// -------------------------------------------------------------------------
// SECTION 2 : ESPACE DE NOMS PRINCIPAL
// -------------------------------------------------------------------------
// Déclaration de l'espace de noms principal nkentseu.

namespace nkentseu {

	// ====================================================================
	// SECTION 2b : NkEnumText, LE TEXTE D'UNE ÉNUMÉRATION (SANS ALLOCATION)
	// ====================================================================

	/**
	 * @brief Texte court de capacité fixe (127 caractères), rendu par ToString().
	 * @note Aucune allocation, aucune bibliothèque standard. Un texte plus long est tronqué. S'affiche avec CStr()
	 *       (par exemple NkPrintln("{}", e.ToString().CStr())).
	 */
	class NkEnumText {
		public:
			/** @brief Nombre de caractères au plus, zéro final non compris. */
			static constexpr nk_size CAPACITY = 127;

			/** @brief Texte vide. */
			NkEnumText() noexcept {
				mText[0] = '\0';
			}

			/**
			 * @brief Copie un texte C (tronqué à la capacité).
			 * @param text Le texte ; nullptr donne un texte vide.
			 */
			NkEnumText(const char *text) noexcept {
				mText[0] = '\0';
				Set(text);
			}

			/** @brief Remplace le contenu. */
			void Set(const char *text) noexcept {
				mLength = 0;
				mText[0] = '\0';
				Append(text);
			}

			/** @brief Ajoute à la fin (tronqué à la capacité). */
			void Append(const char *text) noexcept {
				if (text == nullptr) {
					return;
				}
				while (*text != '\0' && mLength < CAPACITY) {
					mText[mLength++] = *text++;
				}
				mText[mLength] = '\0';
			}

			/**
			 * @brief Le texte terminé par un zéro.
			 * @return Un pointeur dans l'objet, valide tant qu'il vit et n'est pas modifié.
			 */
			[[nodiscard]] const char *CStr() const noexcept {
				return mText;
			}

			/**
			 * @brief La longueur du texte.
			 * @return Le nombre de caractères, zéro final non compris.
			 */
			[[nodiscard]] nk_size Length() const noexcept {
				return mLength;
			}

			/**
			 * @brief Dit si le texte est vide.
			 * @return true si la longueur est nulle.
			 */
			[[nodiscard]] bool Empty() const noexcept {
				return mLength == 0;
			}

			/**
			 * @brief Compare le contenu (et non l'adresse) à un texte C.
			 * @param other Le texte comparé ; nullptr vaut un texte vide.
			 * @return true si les deux textes sont identiques.
			 */
			[[nodiscard]] bool operator==(const char *other) const noexcept {
				return Equals(mText, other);
			}

			/**
			 * @brief Contraire de operator==.
			 * @param other Le texte comparé.
			 * @return true si les deux textes diffèrent.
			 */
			[[nodiscard]] bool operator!=(const char *other) const noexcept {
				return !Equals(mText, other);
			}

			/** @brief Égalité de deux textes C (nullptr = texte vide). */
			static bool Equals(const char *a, const char *b) noexcept {
				if (a == nullptr) {
					a = "";
				}
				if (b == nullptr) {
					b = "";
				}
				while (*a != '\0' && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			/** @brief Vrai si `texte` contient `motif` (motif vide : vrai). */
			static bool Contains(const char *text, const char *pattern) noexcept {
				if (text == nullptr || pattern == nullptr) {
					return false;
				}
				for (; *text != '\0'; ++text) {
					const char *t = text;
					const char *m = pattern;
					while (*m != '\0' && *t == *m) {
						++t;
						++m;
					}
					if (*m == '\0') {
						return true;
					}
				}
				return *pattern == '\0';
			}

		private:
			char mText[CAPACITY + 1];
			nk_size mLength = 0;
	};

	// ====================================================================
	// SECTION 3 : CLASSE TEMPLATE NKENUMERATION (BASE)
	// ====================================================================
	// Wrapper générique pour énumérations avec opérations type-safe.

	/**
	 * @defgroup EnumerationTemplates Templates d'Énumérations Type-Safe
	 * @brief Classes et utilitaires pour manipulation sécurisée d'énumérations
	 * @ingroup CoreUtilities
	 *
	 * Ce système fournit un wrapper autour des enum C++ pour :
	 *   - Éviter les conversions implicites non désirées
	 *   - Supporter les opérations bitwise pour les enums de type flags
	 *   - Faciliter la conversion vers/depuis string pour logging/debug
	 *   - Permettre l'extension via héritage ou spécialisation
	 *
	 * @note
	 *   - BaseType par défaut : int (peut être uint8_t, uint32_t, etc.)
	 *   - Les opérateurs bitwise sont commentés par défaut : les activer si besoin
	 *   - ToString() est virtuel pour personnalisation dans les classes dérivées
	 *
	 * @example
	 * @code
	 * // Définition d'une enum simple
	 * enum class Color : uint8_t { Red = 1, Green = 2, Blue = 4 };
	 *
	 * // Wrapper avec NkEnumeration
	 * using ColorEnum = nkentseu::NkEnumeration<Color, uint8_t>;
	 *
	 * ColorEnum c1(Color::Red);
	 * ColorEnum c2 = Color::Green;  // Conversion implicite depuis Enum
	 *
	 * // Conversion vers type sous-jacent
	 * uint8_t raw = static_cast<uint8_t>(c1);  // ou c1.operator uint8_t()
	 *
	 * // Test de flag (si enum utilisée comme bitmask)
	 * ColorEnum flags = Color::Red | Color::Blue;  // Nécessite opérateur| activé
	 * if (flags.HasFlag(Color::Red)) { /\* ... *\/ }
	 * @endcode
	 */
	/** @{ */

	/**
	 * @brief Wrapper type-safe pour énumérations avec opérations optionnelles
	 * @tparam EnumType Type de l'énumération C++ (enum class)
	 * @tparam BaseType Type entier sous-jacent pour le stockage (défaut: int)
	 * @ingroup EnumerationTemplates
	 *
	 * Cette classe encapsule une valeur d'énumération pour prévenir les
	 * conversions accidentelles tout en permettant un accès contrôlé
	 * aux opérations bitwise et à la sérialisation string.
	 *
	 * @note
	 *   - Les opérateurs bitwise sont commentés par défaut pour éviter
	 *     leur usage accidentel sur des enums non-flags. Décommentez-les
	 *     dans votre spécialisation si vous avez besoin de combinaisons.
	 *   - ToString() retourne une chaîne vide par défaut : surchargez-la
	 *     ou utilisez les macros NK_ENUM_TO_STRING_* pour génération auto.
	 *
	 * @warning
	 *   L'opérateur de conversion vers EnumType peut contourner la sécurité
	 *   du wrapper. Préférer l'accès explicite via .value ou static_cast.
	 */
	template <typename EnumType, typename BaseType = int> class NkEnumeration {
		public:
			// --------------------------------------------------------
			// Types et aliases
			// --------------------------------------------------------

			/** @brief Alias vers le type entier sous-jacent */
			using BASE_TYPE = BaseType;

			// --------------------------------------------------------
			// Constructeurs
			// --------------------------------------------------------

			/**
			 * @brief Constructeur par défaut (valeur initialisée à 0)
			 */
			NkEnumeration() noexcept : value(0) {
			}

			/**
			 * @brief Constructeur depuis une valeur de l'enum
			 * @param e Valeur de l'énumération à encapsuler
			 */
			NkEnumeration(EnumType e) noexcept : value(static_cast<BASE_TYPE>(e)) {
			}

			/**
			 * @brief Constructeur depuis une valeur du type de base
			 * @param v Valeur entière à encapsuler
			 * @note Permet la création de combinaisons de flags non définies dans l'enum
			 */
			NkEnumeration(BASE_TYPE v) noexcept : value(v) {
			}

			// --------------------------------------------------------
			// Opérateurs de conversion (implicites)
			// --------------------------------------------------------

			/**
			 * @brief Conversion implicite vers le type de base
			 * @return Valeur entière stockée
			 * @note Permet l'usage dans des expressions arithmétiques
			 */
			operator BASE_TYPE() const noexcept {
				return value;
			}

			/**
			 * @brief Conversion implicite vers le type enum
			 * @return Valeur convertie en EnumType
			 * @warning Peut masquer des erreurs de type : utiliser avec précaution
			 */
			operator EnumType() const noexcept {
				return static_cast<EnumType>(value);
			}

			// --------------------------------------------------------
			// Méthodes utilitaires
			// --------------------------------------------------------

			/**
			 * @brief Teste si un flag spécifique est présent dans la valeur
			 * @param e Flag à tester (valeur de l'enum)
			 * @return true si le bit correspondant est actif, false sinon
			 * @note Fonctionne uniquement si l'enum est utilisée comme bitmask
			 *
			 * @example
			 * @code
			 * NkEnumeration<Permissions, uint8_t> perms(Permissions::Read | Permissions::Write);
			 * if (perms.HasFlag(Permissions::Read)) { ... } // accès autorisé
			 * @endcode
			 */
			bool HasFlag(EnumType e) const noexcept {
				return (value & static_cast<BASE_TYPE>(e)) != 0;
			}

			/**
			 * @brief Convertit la valeur en représentation string pour débogage
			 * @return Chaîne représentant la valeur (vide par défaut)
			 * @note Méthode virtuelle : à surcharger ou utiliser les macros NK_ENUM_TO_STRING_*
			 *
			 * @example de surcharge manuelle :
			 * @code
			 * NkEnumText ToString() const override {
			 *     switch (static_cast<EnumType>(value)) {
			 *         case EnumType::ValueA: return "ValueA";
			 *         case EnumType::ValueB: return "ValueB";
			 *         default: return "Inconnu";
			 *     }
			 * }
			 * @endcode
			 */
			virtual NkEnumText ToString() const {
				return NkEnumText();
			}

			// --------------------------------------------------------
			// Opérateurs de comparaison
			// --------------------------------------------------------

			/**
			 * @brief Égalité avec un autre NkEnumeration
			 * @param other L'énumération à comparer.
			 * @return true si les deux valeurs entières stockées sont égales.
			 */
			bool operator==(const NkEnumeration &other) const noexcept {
				return value == other.value;
			}

			/**
			 * @brief Inégalité avec un autre NkEnumeration
			 * @param other L'énumération à comparer.
			 * @return true si les deux valeurs entières stockées diffèrent.
			 */
			bool operator!=(const NkEnumeration &other) const noexcept {
				return value != other.value;
			}

			/**
			 * @brief Égalité avec une valeur de l'enum
			 * @param other La valeur de l'enum, convertie en BASE_TYPE pour la comparaison.
			 * @return true si la valeur stockée est égale à other.
			 */
			bool operator==(const EnumType &other) const noexcept {
				return value == static_cast<BASE_TYPE>(other);
			}

			/**
			 * @brief Inégalité avec une valeur de l'enum
			 * @param other La valeur de l'enum, convertie en BASE_TYPE pour la comparaison.
			 * @return true si la valeur stockée diffère de other.
			 */
			bool operator!=(const EnumType &other) const noexcept {
				return value != static_cast<BASE_TYPE>(other);
			}

			// --------------------------------------------------------
			// Opérateurs bitwise (optionnels - décommenter si besoin)
			// --------------------------------------------------------
			// Ces opérateurs sont commentés par défaut car ils ne sont
			// pertinents que pour les enums utilisées comme bitmask/flags.
			// Décommentez les blocs nécessaires dans votre code.

			/*
			// OR avec valeur enum
			NkEnumeration operator|(EnumType e) const noexcept {
				return NkEnumeration(value | static_cast<BASE_TYPE>(e));
			}

			// AND avec valeur enum
			NkEnumeration operator&(EnumType e) const noexcept {
				return NkEnumeration(value & static_cast<BASE_TYPE>(e));
			}

			// OR-assign avec valeur enum
			NkEnumeration& operator|=(EnumType e) noexcept {
				value |= static_cast<BASE_TYPE>(e);
				return *this;
			}

			// AND-assign avec valeur enum
			NkEnumeration& operator&=(EnumType e) noexcept {
				value &= static_cast<BASE_TYPE>(e);
				return *this;
			}

			// OR avec autre NkEnumeration
			NkEnumeration operator|(const NkEnumeration& other) const noexcept {
				return NkEnumeration(value | other.value);
			}

			// AND avec autre NkEnumeration
			NkEnumeration operator&(const NkEnumeration& other) const noexcept {
				return NkEnumeration(value & other.value);
			}
			*/

			// --------------------------------------------------------
			// Affichage : pas d'opérateur de flux (std::ostream interdit). On écrit ToString().CStr() avec NkPrintln.
			// --------------------------------------------------------

		protected:
			// --------------------------------------------------------
			// Membre de données
			// --------------------------------------------------------
			/** @brief Valeur entière stockée (représentation brute de l'enum) */
			BASE_TYPE value;
	};

/** @} */ // End of EnumerationTemplates

// ====================================================================
// SECTION 4 : MACROS POUR GÉNÉRATION DE ToString()
// ====================================================================
// Macros utilitaires pour implémentation automatique de ToString().

/**
 * @defgroup EnumToStringMacros Macros de Conversion Enum → String
 * @brief Macros pour génération automatique de ToString() dans les dérivés
 * @ingroup EnumerationUtilities
 *
 * Ces macros simplifient l'implémentation de ToString() pour les classes
 * dérivées de NkEnumeration. Elles génèrent du code de comparaison
 * valeur-par-valeur ou flag-par-flag selon le cas d'usage.
 *
 * @note
 *   - NK_ENUM_TO_STRING_ADD_CONTENT : pour enums de type flags (OR multiple)
 *   - NK_ENUM_TO_STRING_SET_CONTENT : pour enums simples (valeur unique)
 *   - Les macros génèrent du code dans le scope de ToString(), à utiliser
 *     entre NK_ENUM_TO_STRING_BEGIN et NK_ENUM_TO_STRING_END
 *
 * @warning
 *   Ces macros utilisent le préprocesseur : les noms de valeurs doivent
 *   être des tokens valides. Les espaces ou caractères spéciaux dans les
 *   noms d'enum causeront des erreurs de compilation.
 *
 * @example
 * @code
 * class StatusEnum : public NkEnumeration<Status, uint8_t> {
 * public:
 *     using NkEnumeration::NkEnumeration;  // Hériter des constructeurs
 *
 *     NkEnumText ToString() const override {
 *         NK_ENUM_TO_STRING_BEGIN
 *         NK_ENUM_TO_STRING_SET_CONTENT(Status::Ok)
 *         NK_ENUM_TO_STRING_SET_CONTENT(Status::Error)
 *         NK_ENUM_TO_STRING_SET_CONTENT(Status::Pending)
 *         NK_ENUM_TO_STRING_END(Unknown)
 *     }
 * };
 * @endcode
 */
/** @{ */

/**
 * @brief Début du bloc de génération ToString()
 * @def NK_ENUM_TO_STRING_BEGIN
 * @ingroup EnumToStringMacros
 * @note Initialise une chaîne locale 'str' vide pour accumulation
 */
#define NK_ENUM_TO_STRING_BEGIN                                                                                        \
	virtual NkEnumText ToString() const {                                                                              \
		NkEnumText str;

/**
 * @brief Ajoute le nom d'une valeur si le flag correspondant est actif
 * @def NK_ENUM_TO_STRING_ADD_CONTENT(value_e)
 * @param value_e Nom de la valeur de l'enum à tester
 * @ingroup EnumToStringMacros
 * @note Utilise l'opérateur bitwise & : adapté aux enums de type flags
 * @warning value_e doit être accessible dans le scope (Enum::value_e ou valeur globale)
 */
#define NK_ENUM_TO_STRING_ADD_CONTENT(value_e)                                                                         \
	if (value & static_cast<BASE_TYPE>(value_e)) {                                                                     \
		str.Append(#value_e);                                                                                          \
	}

/**
 * @brief Remplace le contenu si la valeur correspond exactement
 * @def NK_ENUM_TO_STRING_SET_CONTENT(value_e)
 * @param value_e Nom de la valeur de l'enum à comparer
 * @ingroup EnumToStringMacros
 * @note Utilise l'opérateur == : adapté aux enums simples (non-flags)
 */
#define NK_ENUM_TO_STRING_SET_CONTENT(value_e)                                                                         \
	if (value == static_cast<BASE_TYPE>(value_e)) {                                                                    \
		str.Set(#value_e);                                                                                             \
	}

/**
 * @brief Variante avec préfixe Enum:: pour les enum class scoped
 * @def NK_ENUM_TO_STRING_ADD_CONTENT2(value_e)
 * @param value_e Nom court de la valeur (sans préfixe Enum::)
 * @ingroup EnumToStringMacros
 * @note Concatène automatiquement Enum::##value_e via token pasting
 * @warning Requiert que 'Enum' soit un alias défini dans la classe dérivée
 */
#define NK_ENUM_TO_STRING_ADD_CONTENT2(value_e)                                                                        \
	if (value & static_cast<BASE_TYPE>(Enum::value_e)) {                                                               \
		str.Append(#value_e);                                                                                          \
	}

/**
 * @brief Variante SET avec préfixe Enum:: pour les enum class scoped
 * @def NK_ENUM_TO_STRING_SET_CONTENT2(value_e)
 * @param value_e Nom court de la valeur (sans préfixe Enum::)
 * @ingroup EnumToStringMacros
 */
#define NK_ENUM_TO_STRING_SET_CONTENT2(value_e)                                                                        \
	if (value == static_cast<BASE_TYPE>(Enum::value_e)) {                                                              \
		str.Set(#value_e);                                                                                             \
	}

/**
 * @brief Finalise le bloc ToString() avec fallback pour valeur inconnue
 * @def NK_ENUM_TO_STRING_END(not_value)
 * @param not_value Nom à retourner si aucune correspondance n'est trouvée
 * @ingroup EnumToStringMacros
 * @note Retourne la chaîne accumulée, ou le fallback si vide
 */
#define NK_ENUM_TO_STRING_END(not_value)                                                                               \
	return str.Empty() ? NkEnumText(#not_value) : str;                                                                 \
	}

/** @} */ // End of EnumToStringMacros

// ====================================================================
// SECTION 5 : MACROS POUR GÉNÉRATION DE FromString() [EXPÉRIMENTAL]
// ====================================================================
// Macros pour conversion inverse String → Enum (à stabiliser).

/**
 * @defgroup EnumFromStringMacros Macros de Conversion String → Enum
 * @brief Macros expérimentales pour génération de FromString()
 * @ingroup EnumerationUtilities
 * @deprecated Fonctionnalité en développement : API susceptible de changer
 *
 * Ces macros permettent de générer une méthode FromString() pour parser
 * une chaîne et reconstruire une valeur d'enum. Utile pour la configuration
 * via fichiers texte ou arguments en ligne de commande.
 *
 * @warning
 *   - NK_STRING_TO_ENUM_ADD_CONTENT utilise NkEnumText::Contains() (recherche de sous-chaîne) qui peut
 *     matcher des sous-chaînes partielles (ex: "Read" matche "ReadOnly")
 *   - Préférer une comparaison exacte (str == "Value") pour plus de sécurité
 *   - Cette fonctionnalité est expérimentale et peut évoluer
 *
 * @example
 * @code
 * class PermissionEnum : public NkEnumeration<Permission, uint8_t> {
 * public:
 *     using NkEnumeration::NkEnumeration;
 *
 *     static PermissionEnum FromString(const char* input) {
 *         PermissionEnum result;
 *         NK_STRING_TO_ENUM_BEGIN()
 *         NK_STRING_TO_ENUM_SET_CONTENT(Permission::Read)
 *         NK_STRING_TO_ENUM_SET_CONTENT(Permission::Write)
 *         NK_STRING_TO_ENUM_END(Permission::None)
 *     }
 * };
 * @endcode
 */
/** @{ */

/**
 * @brief Début du bloc de génération FromString()
 * @def NK_STRING_TO_ENUM_BEGIN
 * @ingroup EnumFromStringMacros
 * @note Déclare une variable locale 'e' de type enum_name à retourner
 * @deprecated API expérimentale : signature susceptible de changer
 */
#define NK_STRING_TO_ENUM_BEGIN(enum_name)                                                                             \
	static enum_name FromString(const char *str) {                                                                     \
		enum_name e;

/**
 * @brief Ajoute un flag si la sous-chaîne est trouvée dans l'input
 * @def NK_STRING_TO_ENUM_ADD_CONTENT(value_e)
 * @param value_e Nom de la valeur à matcher
 * @ingroup EnumFromStringMacros
 * @note Utilise NkEnumText::Contains() : peut matcher partiellement
 * @deprecated Préférer NK_STRING_TO_ENUM_SET_CONTENT pour matching exact
 */
#define NK_STRING_TO_ENUM_ADD_CONTENT(value_e)                                                                         \
	if (::nkentseu::NkEnumText::Contains(str, #value_e)) {                                                             \
		e.value |= static_cast<BASE_TYPE>(value_e);                                                                    \
	}

/**
 * @brief Assigne la valeur si la chaîne correspond exactement
 * @def NK_STRING_TO_ENUM_SET_CONTENT(value_e)
 * @param value_e Nom de la valeur à matcher exactement
 * @ingroup EnumFromStringMacros
 * @note Utilise NkEnumText::Equals() pour une comparaison exacte (recommandé)
 */
#define NK_STRING_TO_ENUM_SET_CONTENT(value_e)                                                                         \
	if (::nkentseu::NkEnumText::Equals(str, #value_e)) {                                                               \
		e.value = static_cast<BASE_TYPE>(value_e);                                                                     \
	}

/**
 * @brief Finalise le bloc FromString() avec fallback
 * @def NK_STRING_TO_ENUM_END(fallback_value)
 * @param fallback_value Valeur à retourner si aucun match n'est trouvé
 * @ingroup EnumFromStringMacros
 * @deprecated API expérimentale
 */
#define NK_STRING_TO_ENUM_END(fallback_value)                                                                          \
	if (str == nullptr || str[0] == '\0') {                                                                            \
		e.value = static_cast<BASE_TYPE>(fallback_value);                                                              \
	}                                                                                                                  \
	return e;                                                                                                          \
	}

/** @} */ // End of EnumFromStringMacros

// ====================================================================
// SECTION 6 : MACRO DE DÉFINITION RAPIDE D'ENUM
// ====================================================================
// Macro générant enum class + wrapper + opérateurs en une déclaration.

/**
 * @defgroup EnumDefinitionMacro Macro de Définition Concise d'Énumération
 * @brief Macro générant enum class et wrapper NkEnumeration en une ligne
 * @ingroup EnumerationUtilities
 *
 * Cette macro simplifie la définition d'une énumération et de son enveloppe.
 *
 * @note
 *   - Génère : enum class Enum<name> + class <name> wrapper
 *   - Inclut : trois constructeurs et HasFlag(), rien d'autre (ni comparaisons ni conversions)
 *   - Les paramètres 'tostring' et 'methods' sont acceptés mais IGNORÉS : aucun ToString() n'est généré
 *   - NKENTSEU_API : n'est PAS défini : la macro NkEnumeration() ne l'utilise plus
 *
 * @warning
 *   - La macro est complexe : débogage difficile en cas d'erreur
 *   - Les tokens ## dans les macros internes peuvent causer des problèmes
 *     si les noms de valeurs contiennent des caractères spéciaux
 *   - Préférer la définition manuelle pour les enums critiques
 *
 * @example
 * @code
 * // Définition concise d'une enum de status (le bloc ToString() passé ici est ignoré)
 * NkEnumeration(
 *     Status,                    // Nom de la classe wrapper
 *     uint8_t,                   // Type de base pour le stockage
 *     NK_ENUM_TO_STRING_BEGIN    // Début de ToString() personnalisé
 *         NK_ENUM_TO_STRING_SET_CONTENT2(Ok)
 *         NK_ENUM_TO_STRING_SET_CONTENT2(Error)
 *         NK_ENUM_TO_STRING_SET_CONTENT2(Pending)
 *     NK_ENUM_TO_STRING_END(Unknown),  // Fallback si valeur inconnue
 *     ,                          // Pas de méthodes supplémentaires
 *     Ok = 0, Error = 1, Pending = 2  // Valeurs de l'enum
 * );
 *
 * // Usage :
 * Status s(EnumStatus::Ok);
 * bool enErreur = s.HasFlag(EnumStatus::Error);
 * @endcode
 */
/** @{ */

/**
 * @brief Macro de définition complète d'une énumération avec wrapper
 * @param enum_name Nom de la classe wrapper à générer
 * @param default_type Type entier sous-jacent pour le stockage
 * @param tostring Ignoré par la macro (passer du vide)
 * @param methods Ignoré par la macro (passer du vide)
 * @param ... Liste des valeurs de l'enum class (syntaxe enum standard)
 * @ingroup EnumDefinitionMacro
 *
 * @note
 *   Cette macro génère deux entités :
 *   1. enum class Enum<enum_name> : l'énumération C++ type-safe
 *   2. class <enum_name> : le wrapper (trois constructeurs et HasFlag())
 *
 *   Le wrapper déclare l'alias 'using Enum = Enum##enum_name'. L'énumération elle-même s'appelle
 *   Enum<enum_name> dans l'espace de noms englobant.
 */
#define NkEnumeration(enum_name, default_type, tostring, methods, ...)                                                 \
	enum class Enum##enum_name : default_type{__VA_ARGS__};                                                            \
	class enum_name {                                                                                                  \
		protected:                                                                                                     \
			default_type value;                                                                                        \
                                                                                                                       \
		public:                                                                                                        \
			using BASE_TYPE = default_type;                                                                            \
			using Enum = Enum##enum_name;                                                                              \
                                                                                                                       \
			enum_name() noexcept : value(0) {                                                                          \
			}                                                                                                          \
			enum_name(Enum e) noexcept : value(static_cast<default_type>(e)) {                                         \
			}                                                                                                          \
			enum_name(default_type v) noexcept : value(v) {                                                            \
			}                                                                                                          \
			enum_name(const enum_name &other) noexcept : value(other.value) {                                          \
			}                                                                                                          \
                                                                                                                       \
			tostring methods                                                                                           \
                                                                                                                       \
				bool                                                                                                   \
				operator==(const enum_name &other) const noexcept {                                                    \
				return value == other.value;                                                                           \
			}                                                                                                          \
			bool operator!=(const enum_name &other) const noexcept {                                                   \
				return value != other.value;                                                                           \
			}                                                                                                          \
			bool operator==(const Enum &other) const noexcept {                                                        \
				return value == static_cast<BASE_TYPE>(other);                                                         \
			}                                                                                                          \
			bool operator!=(const Enum &other) const noexcept {                                                        \
				return value != static_cast<BASE_TYPE>(other);                                                         \
			}                                                                                                          \
			bool operator==(const BASE_TYPE &other) const noexcept {                                                   \
				return value == static_cast<BASE_TYPE>(other);                                                         \
			}                                                                                                          \
			bool operator!=(const BASE_TYPE &other) const noexcept {                                                   \
				return value != static_cast<BASE_TYPE>(other);                                                         \
			}                                                                                                          \
                                                                                                                       \
			enum_name &operator=(const enum_name &other) noexcept {                                                    \
				this->value = other.value;                                                                             \
				return *this;                                                                                          \
			}                                                                                                          \
                                                                                                                       \
			enum_name operator|(Enum e) const noexcept {                                                               \
				return enum_name(value | static_cast<BASE_TYPE>(e));                                                   \
			}                                                                                                          \
			enum_name operator&(Enum e) const noexcept {                                                               \
				return enum_name(value & static_cast<BASE_TYPE>(e));                                                   \
			}                                                                                                          \
			enum_name &operator|=(Enum e) noexcept {                                                                   \
				value |= static_cast<BASE_TYPE>(e);                                                                    \
				return *this;                                                                                          \
			}                                                                                                          \
			enum_name &operator&=(Enum e) noexcept {                                                                   \
				value &= static_cast<BASE_TYPE>(e);                                                                    \
				return *this;                                                                                          \
			}                                                                                                          \
                                                                                                                       \
			enum_name operator|(const enum_name &e) const noexcept {                                                   \
				return enum_name(value | static_cast<BASE_TYPE>(e.value));                                             \
			}                                                                                                          \
			enum_name operator&(const enum_name &e) const noexcept {                                                   \
				return enum_name(value & static_cast<BASE_TYPE>(e.value));                                             \
			}                                                                                                          \
			enum_name &operator|=(const enum_name &e) noexcept {                                                       \
				value |= static_cast<BASE_TYPE>(e.value);                                                              \
				return *this;                                                                                          \
			}                                                                                                          \
			enum_name &operator&=(const enum_name &e) noexcept {                                                       \
				value &= static_cast<BASE_TYPE>(e.value);                                                              \
				return *this;                                                                                          \
			}                                                                                                          \
                                                                                                                       \
			enum_name operator|(const BASE_TYPE &e) const noexcept {                                                   \
				return enum_name(value | static_cast<BASE_TYPE>(e));                                                   \
			}                                                                                                          \
			enum_name operator&(const BASE_TYPE &e) const noexcept {                                                   \
				return enum_name(value & static_cast<BASE_TYPE>(e));                                                   \
			}                                                                                                          \
			enum_name &operator|=(const BASE_TYPE &e) noexcept {                                                       \
				value |= static_cast<BASE_TYPE>(e);                                                                    \
				return *this;                                                                                          \
			}                                                                                                          \
			enum_name &operator&=(const BASE_TYPE &e) noexcept {                                                       \
				value &= static_cast<BASE_TYPE>(e);                                                                    \
				return *this;                                                                                          \
			}                                                                                                          \
                                                                                                                       \
			operator BASE_TYPE() const noexcept {                                                                      \
				return value;                                                                                          \
			}                                                                                                          \
			operator Enum() const noexcept {                                                                           \
				return static_cast<Enum>(value);                                                                       \
			}                                                                                                          \
                                                                                                                       \
			bool HasFlag(Enum e) const noexcept {                                                                      \
				return (value & static_cast<BASE_TYPE>(e)) != 0;                                                       \
			}                                                                                                          \
	}

	/** @} */ // End of EnumDefinitionMacro

} // namespace nkentseu

#endif // NKENTSEU_CORE_NKENUMERATION_H_INCLUDED

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================