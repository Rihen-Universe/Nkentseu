// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkAssertion.h
// =============================================================================
// Description :
//   Structure de données pour informations d'assertion échouée et actions associées.
//
// Caractéristiques :
//  - Struct NkAssertionInfo : encapsulation des métadonnées d'une assertion échouée
//  - Enum NkAssertAction : politique de gestion des échecs d'assertion
//  - Types nk_char et nk_int32 pour portabilité cross-platform
//  - Header-only : définitions légères sans dépendances lourdes
//  - Compatible avec systèmes de logging et handlers d'assertion personnalisés
//
// Intégration :
//  - Utilise NKCore/NkTypes.h pour les types fondamentaux portables
//  - Peut être inclus par NkDebugBreak.h, NkBuiltin.h, ou systèmes de logging
//  - Conçu pour être utilisé dans des macros d'assertion type NK_ASSERT()
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NkAssertion.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Ce que l'on sait d'une assertion échouée (fichier, ligne, message) et l'action à prendre ensuite.
 * @ingroup CoreModule
 * @note Exemple compilé : Docs/exemples/Foundation/NKCore/assertions.cpp (les fragments de a_compiler/NkAssertion.md)
 * @note Exemples non compilés : Docs/exemples/Foundation/NKCore/a_compiler/NkAssertion.md (trace des fragments)
 */

#pragma once

#ifndef NKENTSEU_CORE_NKASSERTION_H_INCLUDED
#define NKENTSEU_CORE_NKASSERTION_H_INCLUDED

// -------------------------------------------------------------------------
// SECTION 1 : EN-TÊTES ET DÉPENDANCES
// -------------------------------------------------------------------------
// Inclusion des types fondamentaux pour portabilité.

#include "NKCore/NkTypes.h"

// -------------------------------------------------------------------------
// SECTION 2 : ESPACE DE NOMS PRINCIPAL
// -------------------------------------------------------------------------
// Déclaration de l'espace de noms principal nkentseu.

namespace nkentseu {

	// ====================================================================
	// SECTION 3 : STRUCTURE NKASSERTIONINFO
	// ====================================================================
	// Conteneur d'informations contextuelles pour une assertion échouée.

	/**
	 * @defgroup AssertionStructures Structures pour Gestion d'Assertions
	 * @brief Types de données pour capture et traitement des échecs d'assertion
	 * @ingroup AssertUtilities
	 *
	 * Ces structures permettent de capturer le contexte complet d'une
	 * assertion échouée pour logging, débogage, ou prise de décision
	 * dynamique sur l'action à entreprendre.
	 *
	 * @note
	 *   - Tous les champs sont en lecture seule (const) pour sécurité
	 *   - Les chaînes nk_char* pointent vers des littéraux ou buffers statiques
	 *   - Ne pas libérer/modifier les pointeurs : durée de vie gérée par l'appelant
	 *
	 * @example
	 * @code
	 * // Handler personnalisé d'assertions
	 * nkentseu::NkAssertAction HandleAssertion(const nkentseu::NkAssertionInfo& info) {
	 *     // Logging structuré avec contexte complet
	 *     Logger::Error(
	 *         "Assertion failed: %s\n"
	 *         "  Location: %s:%d in %s\n"
	 *         "  Message: %s\n",
	 *         info.expression,
	 *         info.file,
	 *         info.line,
	 *         info.function,
	 *         info.message ? info.message : "(none)"
	 *     );
	 *
	 *     // Décision dynamique selon le contexte
	 *     #if defined(NKENTSEU_DEBUG)
	 *         return nkentseu::NkAssertAction::NK_AssertAction_Break;  // Debugger en debug
	 *     #else
	 *         return nkentseu::NkAssertAction::NK_AssertAction_Abort;  // Crash contrôlé en release
	 *     #endif
	 * }
	 * @endcode
	 */
	/** @{ */

	/**
	 * @brief Informations contextuelles capturées lors d'un échec d'assertion
	 * @struct NkAssertionInfo
	 * @ingroup AssertionStructures
	 *
	 * Cette structure agrège toutes les métadonnées disponibles au moment
	 * où une assertion échoue, permettant un traitement riche et informatif
	 * de l'erreur sans dépendre de variables globales ou d'état partagé.
	 *
	 * @note
	 *   - expression : la condition qui a échoué, sous forme de chaîne littérale
	 *   - message : message optionnel fourni par le développeur via macro
	 *   - file/line/function : contexte source via macros __FILE__, __LINE__, etc.
	 *   - Tous les champs sont des pointeurs const : la structure ne possède pas les données
	 *
	 * @warning
	 *   Les chaînes pointées doivent rester valides pendant toute la durée
	 *   de traitement de l'assertion. En pratique, ce sont des littéraux ou
	 *   des variables statiques, donc cette contrainte est naturellement respectée.
	 */
	struct NkAssertionInfo {
			/**
			 * @brief Expression de l'assertion qui a échoué
			 * @note Exemple: "ptr != nullptr && size > 0"
			 */
			const nk_char *expression;

			/**
			 * @brief Message personnalisé optionnel fourni par le développeur
			 * @note Peut être nullptr si aucun message n'a été spécifié
			 * @example "Buffer pointer must be valid before processing"
			 */
			const nk_char *message;

			/**
			 * @brief Chemin du fichier source contenant l'assertion échouée
			 * @note Valeur de __FILE__ ou équivalent selon le compilateur
			 */
			const nk_char *file;

			/**
			 * @brief Numéro de ligne dans le fichier source
			 * @note Valeur de __LINE__ au point d'échec de l'assertion
			 */
			nk_int32 line;

			/**
			 * @brief Nom de la fonction contenant l'assertion
			 * @note Valeur de __func__, __FUNCTION__ ou __PRETTY_FUNCTION__ selon le compilateur
			 */
			const nk_char *function;
	};

	/** @} */ // End of AssertionStructures

	// ====================================================================
	// SECTION 4 : ÉNUMÉRATION NKASSERTACTION
	// ====================================================================
	// Politiques de gestion des échecs d'assertion.

	/**
	 * @defgroup AssertionActions Actions de Gestion d'Assertions
	 * @brief Énumération des réponses possibles à un échec d'assertion
	 * @ingroup AssertUtilities
	 *
	 * Cette énumération définit les actions qu'un handler d'assertion
	 * peut retourner pour contrôler le flux d'exécution après un échec.
	 *
	 * @note
	 *   - Le handler peut implémenter une logique complexe pour choisir l'action
	 *   - Certaines actions peuvent être ignorées selon la configuration build
	 *   - NK_AssertAction_Ignore et NK_AssertAction_Ignore_All permettent de supprimer du bruit en debug
	 *
	 * @example
	 * @code
	 * // Handler avec logique de décision contextuelle
	 * nkentseu::NkAssertAction SmartAssertionHandler(
	 *     const nkentseu::NkAssertionInfo& info,
	 *     nkentseu::nk_bool isCritical
	 * ) {
	 *     using namespace nkentseu;
	 *
	 *     // Assertions critiques : toujours abort pour sécurité
	 *     if (isCritical) {
	 *         Logger::Critical("Critical assertion failed: %s", info.expression);
	 *         return NkAssertAction::NK_AssertAction_Abort;
	 *     }
	 *
	 *     // En mode debug : break pour inspection au débogueur
	 *     #if defined(NKENTSEU_DEBUG)
	 *         return NkAssertAction::NK_AssertAction_Break;
	 *     #else
	 *         // En release : logger et continuer si possible
	 *         Logger::Error("Assertion failed: %s at %s:%d",
	 *             info.expression, info.file, info.line);
	 *         return NkAssertAction::NK_AssertAction_Continue;
	 *     #endif
	 * }
	 * @endcode
	 */
	/** @{ */

	/**
	 * @brief Actions possibles suite à un échec d'assertion
	 * @enum NkAssertAction
	 * @ingroup AssertionActions
	 *
	 * Chaque valeur représente une stratégie de gestion d'erreur différente,
	 * permettant une flexibilité maximale dans la réponse aux assertions
	 * échouées selon le contexte d'exécution et de build.
	 */
	enum class NkAssertAction : nk_int32 {
		/**
		 * @brief Continuer l'exécution normalement après logging
		 * @note Utile pour les assertions non-critiques en mode release
		 * @warning Peut mener à un comportement indéfini si l'invariant violé est essentiel
		 */
		NK_AssertAction_Continue = 0,

		/**
		 * @brief Interrompre l'exécution et attacher le débogueur
		 * @note Équivalent à un breakpoint programme : permet inspection immédiate
		 * @warning Ne fonctionne que si un débogueur est attaché ; sinon comportement plateforme-dépendant
		 */
		NK_AssertAction_Break = 1,

		/**
		 * @brief Terminer le programme immédiatement avec code d'erreur
		 * @note Utile pour les échecs critiques où continuer serait dangereux
		 * @warning Perte de données possibles : à utiliser avec précaution
		 */
		NK_AssertAction_Abort = 2,

		/**
		 * @brief Ignorer cette assertion spécifique pour le reste de l'exécution
		 * @note Permet de supprimer du bruit pour des assertions connues et acceptées
		 * @warning L'assertion ne sera plus évaluée : risque de masquer de nouveaux problèmes
		 */
		NK_AssertAction_Ignore = 3,

		/**
		 * @brief Ignorer toutes les assertions pour le reste de l'exécution
		 * @note Mode "quiet" pour sessions de débogage focalisées sur d'autres problèmes
		 * @warning Désactive tout le système d'assertions : à utiliser temporairement uniquement
		 */
		NK_AssertAction_Ignore_All = 4
	};

	/** @} */ // End of AssertionActions

} // namespace nkentseu

#endif // NKENTSEU_CORE_NKASSERTION_H_INCLUDED

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================