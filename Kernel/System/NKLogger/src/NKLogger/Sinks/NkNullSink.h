// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkNullSink.h
// =============================================================================
// Description :
//   Sink nul qui ignore tous les messages de log (no-op).
//
// Caractéristiques :
//  - Implémentation minimale de NkISink : toutes les méthodes sont des no-op
//  - Zéro allocation, zéro I/O, zéro overhead : optimal pour désactivation
//  - Thread-safe par conception : aucun état mutable, aucune synchronisation requise
//  - Utilité : désactiver le logging en production, testing sans effets de bord
//  - Export contrôlé via NKENTSEU_LOGGER_CLASS_EXPORT sur la classe
//  - Aucune macro d'export sur les méthodes (héritée de la classe)
//  - Namespace unique : nkentseu (pas de sous-namespace logger)
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Date     : 2024-2026
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NkNullSink.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Une destination nulle : elle accepte chaque ligne et ne l'écrit nulle part.
 * @ingroup LoggerComponents
 * @note Exemple compilé : Docs/exemples/System/NKLogger/asynchrone.cpp
 * @note Exemple compilé : Docs/exemples/System/NKLogger/sink_nul.cpp (les fragments de a_compiler/NkNullSink.md)
 * @note Exemples non compilés : Docs/exemples/System/NKLogger/a_compiler/NkNullSink.md (trace des fragments)
 */

#pragma once

#ifndef NKENTSEU_NKNULLSINK_H
#define NKENTSEU_NKNULLSINK_H

// -------------------------------------------------------------------------
// SECTION 1 : EN-TÊTES ET DÉPENDANCES
// -------------------------------------------------------------------------
// Inclusions standards minimales : ce sink n'a aucune dépendance externe.
// Dépendances projet uniquement pour l'interface de base NkISink.

#include "NKCore/NkTypes.h"
#include "NKMemory/NkUniquePtr.h"
#include "NKLogger/NkSink.h"
#include "NKLogger/NkLogLevel.h"
#include "NKLogger/NkLogMessage.h"
#include "NKLogger/NkLoggerFormatter.h"
#include "NKLogger/NkLoggerApi.h"

// -------------------------------------------------------------------------
// SECTION 2 : DÉCLARATION DU NAMESPACE PRINCIPAL
// -------------------------------------------------------------------------
// Tous les symboles du module logger sont dans le namespace nkentseu.
// Pas de sous-namespace pour simplifier l'usage et l'intégration.

namespace nkentseu {

	// ---------------------------------------------------------------------
	// CLASSE : NkNullSink
	// DESCRIPTION : Implémentation no-op de NkISink pour désactivation/logging test
	// ---------------------------------------------------------------------
	/**
	 * @class NkNullSink
	 * @brief Sink nul qui ignore silencieusement tous les messages de log
	 * @ingroup LoggerSinks
	 *
	 * NkNullSink fournit une implémentation "null object" de l'interface NkISink :
	 *  - Log() : ignore le message sans traitement ni allocation
	 *  - Flush() : no-op immédiat
	 *  - SetFormatter/SetPattern : ignore les paramètres sans effet
	 *  - GetFormatter/GetPattern : retourne nullptr/chaîne vide
	 *
	 * Cas d'usage principaux :
	 *  @b Désactivation du logging en production :
	 *  Remplacer un sink coûteux (fichier, réseau) par NkNullSink pour désactiver
	 *  la sortie sans modifier le code appelant ni les configurations.
	 *
	 *  @b Testing sans effets de bord :
	 *  Utiliser NkNullSink dans les tests unitaires pour éviter l'écriture
	 *  dans des fichiers ou la pollution de la console pendant l'exécution des tests.
	 *
	 *  @b Benchmarking et profiling :
	 *  Éliminer l'overhead du logging pour mesurer les performances brutes
	 *  du code métier sans interférence des appels Log().
	 *
	 * Architecture :
	 *  - Hérite de NkISink : compatibilité totale avec l'API de logging
	 *  - Aucun membre mutable : état constant, thread-safe par conception
	 *  - Méthodes inline potentielles : compilateur peut optimiser les appels
	 *
	 * Thread-safety :
	 *  - Toutes les méthodes sont thread-safe sans synchronisation
	 *  - Aucun état partagé : safe pour appel concurrent depuis multiples threads
	 *  - Aucun mutex requis : overhead minimal garanti
	 *
	 * @note Cette classe est conçue pour être instanciée directement ou via shared_ptr
	 *       et ajoutée à un logger comme n'importe quel autre sink.
	 *
	 * @example Désactivation conditionnelle du logging
	 * @code
	 * #ifdef NKENTSEU_ENABLE_LOGGING
	 *     auto sink = nkentseu::memory::NkMakeShared<nkentseu::NkFileSink>("app.log");
	 * #else
	 *     auto sink = nkentseu::memory::NkMakeShared<nkentseu::NkNullSink>();
	 * #endif
	 *     logger.AddSink(sink);  // Même API, comportement différent
	 * @endcode
	 *
	 * @example Testing sans effets de bord
	 * @code
	 * TEST(MyComponentTest, DoesNotCrash) {
	 *     // Utiliser NkNullSink pour éviter l'écriture dans les logs pendant les tests
	 *     auto nullSink = nkentseu::memory::NkMakeShared<nkentseu::NkNullSink>();
	 *     testLogger.AddSink(nullSink);
	 *
	 *     // Exécuter le code qui logge : aucun effet observable
	 *     componentUnderTest.Process();
	 *
	 *     // Le test passe sans créer de fichiers de log
	 * }
	 * @endcode
	 */
	class NKENTSEU_LOGGER_CLASS_EXPORT NkNullSink : public NkISink {
			// -----------------------------------------------------------------
			// SECTION 3 : MEMBRES PUBLICS
			// -----------------------------------------------------------------
		public:
			// -----------------------------------------------------------------
			// CONSTRUCTEURS ET DESTRUCTEUR
			// -----------------------------------------------------------------
			/**
			 * @defgroup NullSinkCtors Constructeurs de NkNullSink
			 * @brief Initialisation sans état, sans allocation
			 */

			/**
			 * @brief Constructeur par défaut : aucune initialisation requise
			 * @ingroup NullSinkCtors
			 *
			 * @post Aucun état interne initialisé : objet prêt à l'emploi immédiat
			 * @note noexcept implicite : aucune allocation, aucune exception possible
			 * @note Thread-safe : construction safe depuis n'importe quel thread
			 *
			 * @example
			 * @code
			 * // Construction directe sur la stack
			 * nkentseu::NkNullSink nullSink;
			 *
			 * // Ou via shared_ptr pour ajout à un logger
			 * auto sink = nkentseu::memory::NkMakeShared<nkentseu::NkNullSink>();
			 * logger.AddSink(sink);
			 * @endcode
			 */
			NkNullSink();

			/**
			 * @brief Destructeur par défaut : aucun cleanup requis
			 * @ingroup NullSinkCtors
			 *
			 * @note = default : génération automatique par le compilateur
			 * @note Aucune ressource à libérer : fichier, mutex, buffer, etc.
			 * @note noexcept implicite : destruction safe dans tous les contextes
			 */
			~NkNullSink() override;

			// -----------------------------------------------------------------
			// IMPLÉMENTATION DE L'INTERFACE NKISINK (NO-OP)
			// -----------------------------------------------------------------
			/**
			 * @defgroup NullSinkInterface Implémentation de NkISink
			 * @brief Toutes les méthodes sont des no-op pour overhead minimal
			 *
			 * Ces méthodes satisfont le contrat de NkISink sans effectuer
			 * aucun traitement réel. Idéal pour désactivation ou testing.
			 */

			/**
			 * @brief Ignore silencieusement le message de log (no-op)
			 * @param message Message de log ignoré (non utilisé)
			 * @ingroup NullSinkInterface
			 *
			 * @note Aucun traitement : le message est ignoré sans allocation ni I/O
			 * @note Thread-safe : safe pour appel concurrent depuis multiples threads
			 * @note Performance : overhead minimal, potentiellement optimisé par le compilateur
			 *
			 * @example
			 * @code
			 * nkentseu::NkNullSink nullSink;
			 * nkentseu::NkLogMessage msg(nkentseu::NkLogLevel::NK_LogLevel_Error, "Ignored");
			 * nullSink.Log(msg);  // Aucun effet, retour immédiat
			 * @endcode
			 */
			void Log(const NkLogMessage &message) override;

			/**
			 * @brief No-op : aucun buffer à flush pour ce sink
			 * @ingroup NullSinkInterface
			 *
			 * @note Retour immédiat sans opération : aucun buffer interne à vider
			 * @note Thread-safe : safe pour appel concurrent
			 * @note Utile pour compatibilité avec l'API Flush() commune à tous les sinks
			 *
			 * @example
			 * @code
			 * // Flush appelé sur un NkNullSink : no-op silencieux
			 * nullSink.Flush();  // Aucun effet, aucun overhead
			 * @endcode
			 */
			void Flush() override;

			/**
			 * @brief Ignore le formatter fourni (no-op)
			 * @param formatter Pointeur unique ignoré (détruit automatiquement)
			 * @ingroup NullSinkInterface
			 *
			 * @note Le formatter passé est détruit via RAII de NkUniquePtr
			 * @note Aucun état interne modifié : ce sink n'utilise pas de formatter
			 * @note Thread-safe : safe pour appel concurrent
			 *
			 * @example
			 * @code
			 * auto formatter = nkentseu::memory::MakeUnique<nkentseu::NkLoggerFormatter>("%L: %v");
			 * nullSink.SetFormatter(std::move(formatter));  // Formatter détruit, aucun effet
			 * @endcode
			 */
			void SetFormatter(memory::NkUniquePtr<NkLoggerFormatter> formatter) override;

			/**
			 * @brief Ignore le pattern fourni (no-op)
			 * @param pattern Chaîne de pattern ignorée (non utilisée)
			 * @ingroup NullSinkInterface
			 *
			 * @note Aucun état interne modifié : ce sink n'utilise pas de pattern
			 * @note Thread-safe : safe pour appel concurrent
			 * @note Utile pour compatibilité avec l'API SetPattern() commune à tous les sinks
			 *
			 * @example
			 * @code
			 * // SetPattern appelé sur un NkNullSink : ignoré silencieusement
			 * nullSink.SetPattern("[%Y-%m-%d] %v");  // Aucun effet
			 * @endcode
			 */
			void SetPattern(const NkString &pattern) override;

			/**
			 * @brief Retourne nullptr : aucun formatter associé à ce sink
			 * @return nullptr toujours
			 * @ingroup NullSinkInterface
			 *
			 * @note Retour constant : ce sink ne gère pas de formatter interne
			 * @note Thread-safe : lecture safe sans synchronisation
			 * @note Utile pour code générique qui interroge le formatter d'un sink
			 *
			 * @example
			 * @code
			 * if (auto* fmt = nullSink.GetFormatter()) {
			 *     // Cette branche ne sera jamais exécutée pour NkNullSink
			 * } else {
			 *     // Confirmé : NkNullSink n'a pas de formatter
			 * }
			 * @endcode
			 */
			NkLoggerFormatter *GetFormatter() const override;

			/**
			 * @brief Retourne une chaîne vide : aucun pattern associé à ce sink
			 * @return NkString vide toujours
			 * @ingroup NullSinkInterface
			 *
			 * @note Retour constant : ce sink ne gère pas de pattern interne
			 * @note Thread-safe : lecture safe sans synchronisation
			 * @note Utile pour code générique qui interroge le pattern d'un sink
			 *
			 * @example
			 * @code
			 * nkentseu::NkString pattern = nullSink.GetPattern();
			 * if (pattern.Empty()) {
			 *     // Confirmé : NkNullSink n'a pas de pattern configuré
			 * }
			 * @endcode
			 */
			NkString GetPattern() const override;

	}; // class NkNullSink

} // namespace nkentseu

#endif // NKENTSEU_NKNULLSINK_H

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================