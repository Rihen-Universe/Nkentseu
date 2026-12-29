// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkSink.h
// =============================================================================
// Description :
//   Interface de base pour tous les sinks (destinations) de logging.
//
// Caractéristiques :
//  - Interface abstraite NkISink pour polymorphisme des destinations de log
//  - Méthodes pures virtuelles pour l'implémentation obligatoire (Log, Flush)
//  - Méthodes virtuelles avec implémentation par défaut pour configuration
//  - Gestion de formatter via NkUniquePtr pour ownership clair
//  - Filtrage par niveau de log intégré au niveau du sink
//  - Export contrôlé via NKENTSEU_LOGGER_CLASS_EXPORT sur la classe
//  - Aucune macro d'export sur les méthodes (héritée de la classe)
//  - Namespace unique : nkentseu (pas de sous-namespace logger)
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Date     : 2024-2026
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NkSink.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief NkISink : l'interface de toute destination de journal (console, fichier, réseau...).
 * @ingroup LoggerComponents
 * @note Exemple compilé : Docs/exemples/System/NKLogger/sink_perso.cpp (les fragments de a_compiler/NkSink.md)
 * @note Exemples non compilés : Docs/exemples/System/NKLogger/a_compiler/NkSink.md (trace des fragments)
 */

#pragma once

#ifndef NKENTSEU_NKSINK_H
#define NKENTSEU_NKSINK_H

// -------------------------------------------------------------------------
// SECTION 1 : EN-TÊTES ET DÉPENDANCES
// -------------------------------------------------------------------------
// Inclusions standards pour la gestion mémoire et les chaînes.
// Dépendances projet pour les types de log, le formatage et les smart pointers.

#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkString.h"
#include "NKMemory/NkUniquePtr.h"
#include "NKMemory/NkSharedPtr.h"
#include "NKLogger/NkLogLevel.h"
#include "NKLogger/NkLogMessage.h"
#include "NKLogger/NkLoggerFormatter.h"
#include "NKLogger/NkLoggerApi.h"
#include "NKThreading/NkMutex.h"

// -------------------------------------------------------------------------
// SECTION 2 : DÉCLARATION DU NAMESPACE PRINCIPAL
// -------------------------------------------------------------------------
// Tous les symboles du module logger sont dans le namespace nkentseu.
// Pas de sous-namespace pour simplifier l'usage et l'intégration.

namespace nkentseu {

	// ---------------------------------------------------------------------
	// CLASSE : NkISink
	// DESCRIPTION : Interface abstraite pour toutes les destinations de log
	// ---------------------------------------------------------------------
	/**
	 * @class NkISink
	 * @brief Interface de base pour tous les sinks (destinations) de logging
	 * @ingroup LoggerComponents
	 *
	 * Un "sink" représente une destination de sortie pour les messages de log :
	 *  - Console (stdout/stderr avec couleurs)
	 *  - Fichier texte ou binaire
	 *  - Socket réseau (TCP/UDP, syslog)
	 *  - Base de données ou système de métriques
	 *  - Buffer mémoire pour tests ou agrégation
	 *
	 * Architecture :
	 *  - Pattern Strategy : chaque implémentation définit son comportement d'écriture
	 *  - Filtrage intégré : chaque sink peut avoir son propre niveau minimum
	 *  - Formatage configurable : formatter indépendant par sink
	 *  - Thread-safety : à garantir par chaque implémentation concrète
	 *
	 * Cycle de vie :
	 *  - Construction : configuration initiale (nom, niveau, pattern)
	 *  - Log() : appelé pour chaque message passant le filtre
	 *  - Flush() : appelé pour forcer l'écriture des buffers (optionnel)
	 *  - Destruction : cleanup des ressources (fichiers, sockets, etc.)
	 *
	 * @note Cette classe est conçue pour être héritée, pas instanciée directement.
	 * @note Les implémentations concrètes doivent être thread-safe si utilisées
	 *       depuis multiples threads (cas typique des loggers asynchrones).
	 *
	 * @example Pattern d'implémentation minimal
	 * @code
	 * class ConsoleSink : public nkentseu::NkISink {
	 * public:
	 *     void Log(const nkentseu::NkLogMessage& message) override {
	 *         if (!ShouldLog(message.level)) return;
	 *         auto formatted = GetFormatter()->Format(message);
	 *         fprintf(stderr, "%s\n", formatted.CStr());
	 *     }
	 *     void Flush() override { fflush(stderr); }
	 *     // ... autres overrides requis ...
	 * };
	 * @endcode
	 */
	class NKENTSEU_LOGGER_CLASS_EXPORT NkISink {
			// -----------------------------------------------------------------
			// SECTION 3 : MEMBRES PUBLICS
			// -----------------------------------------------------------------
		public:
			// -----------------------------------------------------------------
			// DESTRUCTEUR VIRTUEL
			// -----------------------------------------------------------------
			/**
			 * @defgroup SinkDtor Destructeur
			 * @brief Nettoyage polymorphique des ressources du sink
			 */

			/**
			 * @brief Destructeur virtuel par défaut
			 * @ingroup SinkDtor
			 *
			 * @note = default : génération automatique par le compilateur
			 * @note Virtuel : permet la destruction correcte via pointeur de base
			 * @note Les classes dérivées doivent libérer leurs ressources dans leur propre destructeur
			 *
			 * @example
			 * @code
			 * NkISink* sink = new ConsoleSink();
			 * delete sink;  // Appelle ~ConsoleSink() puis ~NkISink() grâce au virtuel
			 * @endcode
			 */
			virtual ~NkISink();

			// -----------------------------------------------------------------
			// MÉTHODES VIRTUELLES PURES (OBLIGATOIRES)
			// -----------------------------------------------------------------
			/**
			 * @defgroup SinkPureMethods Méthodes Pures Virtuelles
			 * @brief Interface minimale à implémenter pour tout sink concret
			 *
			 * Ces méthodes définissent le contrat de base pour toute destination de log.
			 * Toute classe dérivée DOIT les implémenter sous peine d'erreur de compilation.
			 */

			/**
			 * @fn Log
			 * @brief Écrit un message de log vers la destination du sink
			 * @param message Message de log contenant toutes les métadonnées
			 * @ingroup SinkPureMethods
			 *
			 * @note Cette méthode est le point d'entrée principal pour l'écriture des logs
			 * @note Doit respecter le niveau de log configuré via ShouldLog()
			 * @note Doit appliquer le formatter courant si configuré
			 * @note Thread-safety : à garantir par l'implémentation concrète
			 *
			 * @par Comportement attendu :
			 *  1. Vérifier ShouldLog(message.level) pour filtrage
			 *  2. Formater le message via GetFormatter()->Format() si disponible
			 *  3. Écrire le résultat vers la destination (console, fichier, réseau, etc.)
			 *  4. Gérer les erreurs d'E/O de manière robuste (ne pas crasher l'app)
			 *
			 * @example
			 * @code
			 * void FileSink::Log(const NkLogMessage& message) {
			 *     if (!ShouldLog(message.level)) return;
			 *
			 *     NkString output;
			 *     if (auto* fmt = GetFormatter()) {
			 *         output = fmt->Format(message);
			 *     } else {
			 *         output = message.message;  // Fallback minimal
			 *     }
			 *
			 *     // Écriture avec gestion d'erreur
			 *     if (fwrite(output.CStr(), 1, output.Length(), mFile) != output.Length()) {
			 *         // Gérer l'erreur d'écriture (logging vers stderr en fallback ?)
			 *     }
			 * }
			 * @endcode
			 */
			virtual void Log(const NkLogMessage &message) = 0;

			/**
			 * @fn Flush
			 * @brief Force l'écriture immédiate des données en buffer
			 * @ingroup SinkPureMethods
			 *
			 * @note Cette méthode est appelée pour garantir la persistance des logs
			 * @note Critique pour : crash recovery, debugging temps-réel, audits
			 * @note Peut être un no-op pour les sinks sans buffering (ex: console directe)
			 * @note Thread-safety : doit être safe pour appel concurrent avec Log()
			 *
			 * @par Cas d'usage typiques :
			 *  - Avant un shutdown propre de l'application
			 *  - Après un message de niveau NK_LogLevel_Critical ou NK_LogLevel_Fatal
			 *  - Périodiquement via un timer pour éviter la perte de logs en buffer
			 *
			 * @example
			 * @code
			 * void FileSink::Flush() {
			 *     if (mFile != nullptr) {
			 *         fflush(mFile);  // Force l'écriture du buffer C stdio
			 *         #ifdef NKENTSEU_PLATFORM_WINDOWS
			 *             _commit(_fileno(mFile));  // Force flush OS sur Windows
			 *         #else
			 *             fsync(fileno(mFile));     // Force flush OS sur POSIX
			 *         #endif
			 *     }
			 * }
			 * @endcode
			 */
			virtual void Flush() = 0;

			/**
			 * @fn SetFormatter
			 * @brief Définit le formatter utilisé par ce sink
			 * @param formatter Pointeur unique vers le nouveau formatter à adopter
			 * @ingroup SinkPureMethods
			 *
			 * @note Transfert de propriété : le sink devient propriétaire du formatter
			 * @note Le formatter précédent est automatiquement détruit (RAII via NkUniquePtr)
			 * @note Thread-safety : synchronisation requise si appelé pendant Log()
			 *
			 * @example
			 * @code
			 * // Création d'un formatter avec pattern personnalisé
			 * auto formatter = memory::MakeUnique<NkLoggerFormatter>("[%L] %v");
			 *
			 * // Transfert au sink : le sink prend possession
			 * sink->SetFormatter(std::move(formatter));
			 *
			 * // formatter est maintenant nullptr, le sink gère la durée de vie
			 * @endcode
			 */
			virtual void SetFormatter(memory::NkUniquePtr<NkLoggerFormatter> formatter) = 0;

			/**
			 * @fn SetPattern
			 * @brief Définit le pattern de formatage via création interne de formatter
			 * @param pattern Chaîne de pattern style spdlog à parser
			 * @ingroup SinkPureMethods
			 *
			 * @note Méthode de convenance : crée un NkLoggerFormatter interne avec le pattern
			 * @note Équivalent à SetFormatter(MakeUnique<NkLoggerFormatter>(pattern))
			 * @note Thread-safety : synchronisation requise si appelé pendant Log()
			 *
			 * @example
			 * @code
			 * // Pattern simple : niveau + message
			 * sink->SetPattern("%L: %v");
			 *
			 * // Pattern détaillé avec timestamp et thread
			 * sink->SetPattern("[%Y-%m-%d %H:%M:%S.%e] [%L] [%t] %v");
			 *
			 * // Pattern avec couleurs console
			 * sink->SetPattern("[%^%L%$] %v");
			 * @endcode
			 */
			virtual void SetPattern(const NkString &pattern) = 0;

			/**
			 * @fn GetFormatter
			 * @brief Obtient le formatter courant utilisé par ce sink
			 * @return Pointeur brut vers le formatter, ou nullptr si non configuré
			 * @ingroup SinkPureMethods
			 *
			 * @note Retourne un pointeur brut non-possédé : ne pas delete
			 * @note Le pointeur peut devenir invalide après SetFormatter() ou destruction du sink
			 * @note Thread-safety : lecture safe si pas de modification concurrente
			 *
			 * @example
			 * @code
			 * if (auto* fmt = sink->GetFormatter()) {
			 *     // Utilisation temporaire du formatter
			 *     NkString preview = fmt->Format(sampleMessage);
			 *     Logger::Log(NkLogLevel::NK_LogLevel_Debug, "Preview: %s", preview.CStr());
			 * }
			 * @endcode
			 */
			virtual NkLoggerFormatter *GetFormatter() const = 0;

			/**
			 * @fn GetPattern
			 * @brief Obtient le pattern de formatage courant
			 * @return Chaîne NkString contenant le pattern, ou vide si non configuré
			 * @ingroup SinkPureMethods
			 *
			 * @note Retour par valeur : copie du pattern interne (safe pour usage prolongé)
			 * @note Utile pour sauvegarde de configuration ou affichage de debug
			 * @note Thread-safety : lecture safe si pas de modification concurrente
			 *
			 * @example
			 * @code
			 * // Sauvegarde de la configuration courante
			 * NkString currentPattern = sink->GetPattern();
			 * Config::SetString("logging.sink.pattern", currentPattern.CStr());
			 * @endcode
			 */
			virtual NkString GetPattern() const = 0;

			// -----------------------------------------------------------------
			// MÉTHODES VIRTUELLES AVEC IMPLÉMENTATION PAR DÉFAUT (OPTIONNELLES)
			// -----------------------------------------------------------------
			/**
			 * @defgroup SinkOptionalMethods Méthodes Optionnelles
			 * @brief Méthodes de configuration avec comportement par défaut
			 *
			 * Ces méthodes ont une implémentation par défaut dans NkISink.
			 * Les classes dérivées peuvent les surcharger pour un comportement personnalisé,
			 * ou les utiliser telles quelles si le comportement par défaut convient.
			 */

			/**
			 * @fn SetLevel
			 * @brief Définit le niveau minimum de log pour ce sink
			 * @param level Niveau minimum : seuls les messages >= level seront loggés
			 * @ingroup SinkOptionalMethods
			 *
			 * @note Niveau par défaut : NkLogLevel::NK_LogLevel_Trace (le plus verbeux)
			 * @note Filtrage appliqué dans ShouldLog() : level >= m_Level
			 * @note Thread-safety : synchronisation requise si appelé pendant Log()
			 *
			 * @example
			 * @code
			 * // Sink console : uniquement warnings et plus graves
			 * consoleSink->SetLevel(NkLogLevel::NK_LogLevel_Warn);
			 *
			 * // Sink fichier debug : tous les niveaux pour investigation
			 * debugFileSink->SetLevel(NkLogLevel::NK_LogLevel_Trace);
			 *
			 * // Sink production : uniquement erreurs critiques
			 * prodSink->SetLevel(NkLogLevel::NK_LogLevel_Error);
			 * @endcode
			 */
			virtual void SetLevel(NkLogLevel level);

			/**
			 * @fn GetLevel
			 * @brief Obtient le niveau minimum de log configuré pour ce sink
			 * @return NkLogLevel représentant le seuil de filtrage actuel
			 * @ingroup SinkOptionalMethods
			 *
			 * @note Retourne la valeur de m_Level : NK_LogLevel_Trace par défaut
			 * @note Utile pour affichage de configuration ou validation de setup
			 * @note Thread-safety : lecture safe si pas de modification concurrente
			 *
			 * @example
			 * @code
			 * // Vérification de configuration au startup
			 * auto level = sink->GetLevel();
			 * if (level > NkLogLevel::NK_LogLevel_Info) {
			 *     Logger::Log(NkLogLevel::NK_LogLevel_Warn,
			 *         "Sink '%s' configured with high threshold: %s",
			 *         sink->GetName().CStr(),
			 *         NkLogLevelToString(level));
			 * }
			 * @endcode
			 */
			virtual NkLogLevel GetLevel() const;

			/**
			 * @fn ShouldLog
			 * @brief Vérifie si un niveau de log donné devrait être traité par ce sink
			 * @param level Niveau de log à évaluer
			 * @return true si level >= m_Level, false sinon (message filtré)
			 * @ingroup SinkOptionalMethods
			 *
			 * @note Méthode clé pour le filtrage précoce : éviter le formatage inutile
			 * @note Utilisée en début de Log() pour short-circuit les messages non pertinents
			 * @note Thread-safety : lecture safe de m_Level (atomic si nécessaire en dérivée)
			 *
			 * @example
			 * @code
			 * void MySink::Log(const NkLogMessage& message) {
			 *     // Filtrage précoce : éviter tout travail si message ignoré
			 *     if (!ShouldLog(message.level)) {
			 *         return;  // Message filtré, aucun traitement supplémentaire
			 *     }
			 *
			 *     // ... traitement coûteux uniquement pour messages pertinents ...
			 *     auto formatted = GetFormatter()->Format(message);
			 *     WriteToDestination(formatted);
			 * }
			 * @endcode
			 */
			virtual bool ShouldLog(NkLogLevel level) const;

			/**
			 * @fn SetEnabled
			 * @brief Active ou désactive temporairement ce sink sans le supprimer
			 * @param enabled true pour activer, false pour désactiver
			 * @ingroup SinkOptionalMethods
			 *
			 * @note État par défaut : true (activé)
			 * @note Un sink désactivé ignore tous les appels à Log() (no-op)
			 * @note Utile pour : debugging conditionnel, feature flags, tests A/B
			 * @note Thread-safety : synchronisation requise si appelé pendant Log()
			 *
			 * @example
			 * @code
			 * // Désactiver les logs verbeux en production
			 * #ifndef NKENTSEU_DEBUG
			 *     debugSink->SetEnabled(false);
			 * #endif
			 *
			 * // Activer temporairement pour investigation d'un bug
			 * void EnableDebugLogging() {
			 *     debugSink->SetEnabled(true);
			 *     Logger::Log(NkLogLevel::NK_LogLevel_Info, "Debug logging enabled for troubleshooting");
			 * }
			 * @endcode
			 */
			virtual void SetEnabled(bool enabled);

			/**
			 * @fn IsEnabled
			 * @brief Vérifie si ce sink est actuellement activé
			 * @return true si le sink traite les messages, false s'il les ignore
			 * @ingroup SinkOptionalMethods
			 *
			 * @note Retourne la valeur de m_Enabled : true par défaut
			 * @note Utile pour affichage de statut ou logique conditionnelle
			 * @note Thread-safety : lecture safe si pas de modification concurrente
			 *
			 * @example
			 * @code
			 * // Affichage de l'état des sinks dans une commande de debug
			 * for (auto& sink : Logger::GetSinks()) {
			 *     printf("Sink '%s': %s (level: %s)\n",
			 *         sink->GetName().CStr(),
			 *         sink->IsEnabled() ? "active" : "disabled",
			 *         NkLogLevelToString(sink->GetLevel()));
			 * }
			 * @endcode
			 */
			virtual bool IsEnabled() const;

			/**
			 * @fn GetName
			 * @brief Obtient le nom identifiant ce sink
			 * @return NkString contenant le nom, ou vide si non configuré
			 * @ingroup SinkOptionalMethods
			 *
			 * @note Nom par défaut : chaîne vide
			 * @note Utile pour : logging de debug, configuration, identification dans les erreurs
			 * @note Thread-safety : lecture safe si pas de modification concurrente
			 *
			 * @example
			 * @code
			 * // Logging d'erreur avec identification du sink fautif
			 * if (!sink->Log(message)) {
			 *     Logger::Log(NkLogLevel::NK_LogLevel_Error,
			 *         "Failed to write to sink '%s'",
			 *         sink->GetName().CStr());
			 * }
			 * @endcode
			 */
			virtual NkString GetName() const;

			/**
			 * @fn SetName
			 * @brief Définit le nom identifiant ce sink
			 * @param name Nouvelle chaîne de nom à associer au sink
			 * @ingroup SinkOptionalMethods
			 *
			 * @note Nom recommandé : court, unique, descriptif (ex: "console", "file_debug")
			 * @note Thread-safety : synchronisation requise si appelé pendant Log()
			 *
			 * @example
			 * @code
			 * // Configuration explicite des noms pour identification
			 * consoleSink->SetName("console");
			 * fileSink->SetName("app.log");
			 * syslogSink->SetName("syslog");
			 *
			 * // Utilisation dans les messages de diagnostic
			 * Logger::Log(NkLogLevel::NK_LogLevel_Info,
			 *     "Initialized %zu sinks: console, file, syslog",
			 *     Logger::GetSinkCount());
			 * @endcode
			 */
			virtual void SetName(const NkString &name);

			// -----------------------------------------------------------------
			// SECTION 4 : MEMBRES PROTÉGÉS (POUR HÉRITAGE)
			// -----------------------------------------------------------------
			/**
			 * @brief Vrai si le motif ou le formateur de ce sink a été fixé directement sur lui
			 * (SetPattern/SetFormatter)
			 * @note Un logger ne propage alors plus SON motif vers ce sink : le réglage propre du sink l'emporte
			 */
			[[nodiscard]] bool HasOwnPattern() const noexcept {
				return m_OwnPattern;
			}

			/** @brief Marque le motif de ce sink comme propre (à appeler dans SetPattern/SetFormatter des sinks) */
			void MarkOwnPattern() noexcept {
				m_OwnPattern = true;
			}

		protected:
			// -----------------------------------------------------------------
			// VARIABLES MEMBRES PROTÉGÉES (ÉTAT PARTAGÉ AVEC LES DÉRIVÉES)
			// -----------------------------------------------------------------
			/**
			 * @defgroup SinkProtectedMembers Membres Protégés
			 * @brief État interne accessible aux classes dérivées pour implémentation
			 *
			 * Ces membres sont protégés pour permettre aux classes dérivées
			 * d'accéder et de modifier l'état de configuration du sink.
			 *
			 * Thread-safety :
			 *  - Ces membres ne sont PAS thread-safe par défaut
			 *  - Les dérivées doivent synchroniser l'accès si modifiés depuis multiples threads
			 *  - Alternative : utiliser des atomiques ou mutex internes dans les dérivées
			 */

			/**
			 * @brief Niveau minimum de log pour filtrage des messages
			 * @ingroup SinkProtectedMembers
			 * @note Défaut : NK_LogLevel_Trace (accepte tous les niveaux)
			 * @note Comparaison : message.level >= m_Level pour autoriser le log
			 */
			NkLogLevel m_Level = NkLogLevel::NK_LogLevel_Trace;

			/**
			 * @brief Indicateur d'activation/désactivation du sink
			 * @ingroup SinkProtectedMembers
			 * @note Défaut : true (sink actif)
			 * @note Si false : Log() doit être un no-op immédiat
			 */
			bool m_Enabled = true;

			/**
			 * @brief Nom identifiant ce sink pour logging et configuration
			 * @ingroup SinkProtectedMembers
			 * @note Défaut : chaîne vide
			 * @note Recommandé : définir un nom explicite dans le constructeur dérivé
			 */
			NkString m_Name = NkString();

			/** @brief Vrai après SetPattern/SetFormatter appelés sur ce sink : le motif du logger ne l'écrase plus */
			bool m_OwnPattern = false;

	}; // class NkISink

	// ---------------------------------------------------------------------
	// TYPE ALIAS POUR GESTION DE MÉMOIRE DES SINKS
	// ---------------------------------------------------------------------
	/**
	 * @typedef NkSinkPtr
	 * @brief Pointeur partagé vers NkISink pour ownership multiple
	 * @ingroup LoggerTypes
	 *
	 * Alias vers memory::NkSharedPtr<NkISink> pour :
	 *  - Partage de sink entre plusieurs loggers ou composants
	 *  - Durée de vie gérée par comptage de références
	 *  - Compatibilité avec le système d'allocateur du projet
	 *
	 * @note Thread-safety : NkSharedPtr doit être thread-safe pour inc/dec refcount
	 * @note Usage typique : stockage dans un vector de sinks du logger principal
	 *
	 * @example
	 * @code
	 * // Création d'un sink partagé entre plusieurs loggers
	 * auto sharedFileSink = memory::NkMakeShared<NkFileSink>("app.log");
	 *
	 * // Ajout à plusieurs loggers (module A et module B)
	 * loggerA.AddSink(sharedFileSink);
	 * loggerB.AddSink(sharedFileSink);
	 *
	 * // Le sink reste valide tant qu'au moins un logger l'utilise
	 * @endcode
	 */
	using NkSinkPtr = memory::NkSharedPtr<NkISink>;

	/**
	 * @typedef NkSinkUniquePtr
	 * @brief Pointeur unique vers NkISink pour ownership exclusif
	 * @ingroup LoggerTypes
	 *
	 * Alias vers memory::NkUniquePtr<NkISink> pour :
	 *  - Ownership exclusif d'un sink par un seul logger
	 *  - Transfert de propriété via move semantics
	 *  - Libération automatique à la destruction du propriétaire
	 *
	 * @note Thread-safety : le pointeur lui-même n'est pas thread-safe,
	 *       mais l'objet pointé peut être utilisé depuis multiples threads
	 *       si l'implémentation du sink est thread-safe.
	 *
	 * @example
	 * @code
	 * // Création d'un sink avec ownership exclusif
	 * NkSinkUniquePtr consoleSink = memory::MakeUnique<NkConsoleSink>();
	 *
	 * // Transfert au logger : le logger prend possession
	 * logger.AddSink(std::move(consoleSink));
	 *
	 * // consoleSink est maintenant nullptr, le logger gère la durée de vie
	 * @endcode
	 */
	using NkSinkUniquePtr = memory::NkUniquePtr<NkISink>;

} // namespace nkentseu

#endif // NKENTSEU_NKSINK_H

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================