// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkLogMessage.h
// =============================================================================
// Description :
//   Structure contenant toutes les informations d'un message de log.
//
// Caractéristiques :
//  - Structure POD-like avec constructeurs flexibles pour usage optimisé
//  - Méthodes utilitaires pour conversion temporelle et validation
//  - Intégration avec NkString pour gestion mémoire cohérente
//  - Export contrôlé via NKENTSEU_LOGGER_CLASS_EXPORT sur la structure
//  - Aucune macro d'export sur les méthodes (héritée de la classe)
//  - Compatible header-only via NKENTSEU_LOGGER_API_INLINE si nécessaire
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Date     : 2024-2026
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NkLogMessage.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief NkLogMessage : tout ce que porte une ligne de journal (niveau, texte, instant, fil, source, nom du journal).
 * @ingroup LoggerComponents
 * @note Exemple compilé : Docs/exemples/System/NKLogger/motifs.cpp
 * @note Exemple compilé : Docs/exemples/System/NKLogger/message_journal.cpp (les fragments de
 * a_compiler/NkLogMessage.md)
 * @note Exemples non compilés : Docs/exemples/System/NKLogger/a_compiler/NkLogMessage.md (trace des fragments)
 */

#pragma once

#ifndef NKENTSEU_LOGGER_NKLOGMESSAGE_H
#define NKENTSEU_LOGGER_NKLOGMESSAGE_H

// -------------------------------------------------------------------------
// SECTION 1 : EN-TÊTES ET DÉPENDANCES
// -------------------------------------------------------------------------
// Inclusions standards pour le temps et les types de base.
// Dépendances projet pour NkString et NkLogLevel.

#include <ctime>
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkString.h"
#include "NKLogger/NkLogLevel.h"
#include "NKLogger/NkLoggerApi.h"

// -------------------------------------------------------------------------
// SECTION 2 : DÉCLARATION DU NAMESPACE PRINCIPAL
// -------------------------------------------------------------------------
// Encapsulation des types logger dans le namespace dédié.

namespace nkentseu {

	// ---------------------------------------------------------------------
	// STRUCTURE : NkLogMessage
	// DESCRIPTION : Conteneur complet d'un événement de logging
	// ---------------------------------------------------------------------
	/**
	 * @struct NkLogMessage
	 * @brief Représentation complète d'un message de log avec métadonnées
	 * @ingroup LoggerTypes
	 *
	 * Cette structure contient toutes les informations nécessaires pour
	 * formatter, filtrer et router un message de log vers ses destinations.
	 *
	 * Organisation mémoire :
	 *  - Champs scalaires en premier pour alignement optimal
	 *  - NkString à la fin pour flexibilité d'allocation
	 *  - Taille totale : ~120-200 bytes selon implémentation NkString
	 *
	 * Thread-safety :
	 *  - Structure copyable et movable par défaut
	 *  - Aucune synchronisation interne : à gérer par le caller si partagé
	 *
	 * @note Les champs sourceFile/sourceLine/functionName sont optionnels.
	 *       Ils peuvent être omis en production pour réduire l'overhead.
	 *
	 * @example
	 * @code
	 * // Construction minimale
	 * NkLogMessage msg(NkLogLevel::NK_LogLevel_Info, "Application started");
	 *
	 * // Construction avec métadonnées de debug
	 * NkLogMessage debugMsg(
	 *     NkLogLevel::NK_LogLevel_Debug,
	 *     "Buffer allocated",
	 *     __FILE__, __LINE__, __FUNCTION__,
	 *     "MemoryManager"
	 * );
	 * @endcode
	 */
	struct NKENTSEU_LOGGER_CLASS_EXPORT NkLogMessage {
			// -----------------------------------------------------------------
			// SECTION 3 : DONNÉES TEMPORELLES
			// -----------------------------------------------------------------
			/**
			 * @defgroup LogMessageTimestamp Champs Temporels
			 * @brief Informations de timestamp pour ordonnancement et affichage
			 */

			/**
			 * @brief Timestamp en nanosecondes depuis Unix epoch (UTC)
			 * @ingroup LogMessageTimestamp
			 */
			uint64 timestamp;

			// -----------------------------------------------------------------
			// SECTION 4 : INFORMATIONS DE THREAD
			// -----------------------------------------------------------------
			/**
			 * @defgroup LogMessageThread Champs Thread
			 * @brief Identifiants pour corrélation et debugging multi-thread
			 */

			/**
			 * @brief ID numérique unique du thread émetteur
			 * @ingroup LogMessageThread
			 */
			uint32 threadId;

			/**
			 * @brief Nom lisible du thread (optionnel, peut être vide)
			 * @ingroup LogMessageThread
			 * @note Alloué dynamiquement via NkString : éviter en chemin critique
			 */
			NkString threadName;

			// -----------------------------------------------------------------
			// SECTION 5 : INFORMATIONS DE LOG PRINCIPALES
			// -----------------------------------------------------------------
			/**
			 * @defgroup LogMessageCore Champs Principaux de Log
			 * @brief Données essentielles pour tout message de log
			 */

			/**
			 * @brief Niveau de sévérité du message
			 * @ingroup LogMessageCore
			 */
			NkLogLevel level;

			/**
			 * @brief Contenu textuel du message de log
			 * @ingroup LogMessageCore
			 * @note Supporte UTF-8 via NkString pour internationalisation
			 */
			NkString message;

			/**
			 * @brief Nom du logger émetteur (hiérarchie pointée optionnelle)
			 * @ingroup LogMessageCore
			 * @example "nkentseu.renderer.texture", "nkentseu.network.http"
			 */
			NkString loggerName;

			// -----------------------------------------------------------------
			// SECTION 6 : INFORMATIONS DE SOURCE (DEBUG/DEV)
			// -----------------------------------------------------------------
			/**
			 * @defgroup LogMessageSource Champs de Source Code
			 * @brief Métadonnées pour tracing et debugging (optionnelles en prod)
			 *
			 * @note Ces champs peuvent être désactivés via NKLOGGER_DISABLE_SOURCE_INFO
			 *       pour réduire la taille des messages en production.
			 */

			/**
			 * @brief Chemin du fichier source ayant émis le log
			 * @ingroup LogMessageSource
			 * @note Peut être relatif ou absolu selon configuration du build
			 */
			NkString sourceFile;

			/**
			 * @brief Numéro de ligne dans le fichier source
			 * @ingroup LogMessageSource
			 * @note Valeur 0 indique une information de ligne non disponible
			 */
			uint32 sourceLine;

			/**
			 * @brief Nom de la fonction/méthode émettrice
			 * @ingroup LogMessageSource
			 * @note Inclut les paramètres templates si compilé avec RTTI
			 */
			NkString functionName;

			// -----------------------------------------------------------------
			// SECTION 7 : CONSTRUCTEURS
			// -----------------------------------------------------------------
			/**
			 * @defgroup LogMessageCtors Constructeurs de NkLogMessage
			 * @brief Constructeurs avec différents niveaux de détail
			 */

			/**
			 * @brief Constructeur par défaut - initialise avec valeurs neutres
			 * @ingroup LogMessageCtors
			 *
			 * @post timestamp = now, threadId = current, level = NK_LogLevel_Info
			 * @post Tous les NkString sont vides, sourceLine = 0
			 *
			 * @note Appel NkGetNowNs() : coût ~20-50 cycles selon plateforme
			 */
			NkLogMessage();

			/**
			 * @brief Constructeur avec niveau et message uniquement
			 * @ingroup LogMessageCtors
			 *
			 * @param lvl Niveau de sévérité du message
			 * @param msg Contenu textuel du message (copié via NkString)
			 * @param logger Nom optionnel du logger émetteur
			 *
			 * @post Les autres champs sont initialisés comme le constructeur par défaut
			 * @note Constructor delegation vers NkLogMessage() pour cohérence
			 *
			 * @example
			 * @code
			 * NkLogMessage info(NkLogLevel::NK_LogLevel_Info, "Server listening on port 8080");
			 * NkLogMessage custom(NkLogLevel::NK_LogLevel_Warn, "High memory usage", "Monitor");
			 * @endcode
			 */
			NkLogMessage(NkLogLevel lvl, const NkString &msg, const NkString &logger = "");

			/**
			 * @brief Constructeur complet avec métadonnées de source
			 * @ingroup LogMessageCtors
			 *
			 * @param lvl Niveau de sévérité du message
			 * @param msg Contenu textuel du message
			 * @param file Chemin du fichier source (optionnel, peut être vide)
			 * @param line Numéro de ligne source (0 = non spécifié)
			 * @param func Nom de la fonction émettrice (optionnel)
			 * @param logger Nom du logger émetteur (optionnel)
			 *
			 * @post Délègue au constructeur à 3 paramètres puis complète les champs source
			 * @note Utilisation typique via macros : LOG_INFO("msg") → __FILE__, __LINE__, __func__
			 *
			 * @example
			 * @code
			 * // Usage manuel
			 * NkLogMessage dbg(
			 *     NkLogLevel::NK_LogLevel_Debug,
			 *     "Pointer value",
			 *     "debug.cpp",
			 *     142,
			 *     "InspectValue",
			 *     "Debugger"
			 * );
			 *
			 * // Usage via macro (recommandé)
			 * #define LOG_DEBUG(msg) NkLogMessage(NkLogLevel::NK_LogLevel_Debug, msg, __FILE__, __LINE__, __FUNCTION__)
			 * @endcode
			 */
			NkLogMessage(NkLogLevel lvl, const NkString &msg, const NkString &file, uint32 line, const NkString &func,
						 const NkString &logger = "");

			/**
			 * @brief Destructeur par défaut - libération automatique des NkString
			 * @ingroup LogMessageCtors
			 *
			 * @note = default : génération automatique par le compilateur
			 * @note Aucun cleanup manuel nécessaire grâce à RAII de NkString
			 */
			~NkLogMessage() = default;

			// -----------------------------------------------------------------
			// SECTION 8 : MÉTHODES UTILITAIRES
			// -----------------------------------------------------------------
			/**
			 * @defgroup LogMessageUtils Méthodes Utilitaires
			 * @brief Fonctions d'interrogation et de manipulation des messages
			 */

			/**
			 * @fn Reset
			 * @brief Réinitialise tous les champs aux valeurs par défaut
			 * @ingroup LogMessageUtils
			 *
			 * @post Équivalent à un appel au constructeur par défaut
			 * @post timestamp et threadId sont recalculés au moment de l'appel
			 * @note Utile pour le pooling de messages et réutilisation d'objets
			 *
			 * @example
			 * @code
			 * NkLogMessage msg;
			 * for (int i = 0; i < 1000; ++i) {
			 *     msg.Reset();  // Réutilise la même instance
			 *     msg.level = NkLogLevel::NK_LogLevel_Info;
			 *     msg.message = Format("Iteration %d", i);
			 *     Logger::Push(msg);
			 * }
			 * @endcode
			 */
			void Reset();

			/**
			 * @fn IsValid
			 * @brief Vérifie la validité minimale du message pour traitement
			 * @return true si message non vide ET timestamp valide, false sinon
			 * @ingroup LogMessageUtils
			 *
			 * @note Critères de validation :
			 *   - message.Empty() == false (contenu requis)
			 *   - timestamp > 0 (horodatage requis)
			 * @note Les autres champs sont optionnels et n'affectent pas la validité
			 *
			 * @example
			 * @code
			 * if (msg.IsValid()) {
			 *     LoggerBackend::Process(msg);
			 * } else {
			 *     // Ignorer les messages mal formés ou vides
			 * }
			 * @endcode
			 */
			bool IsValid() const;

			/**
			 * @fn GetLocalTime
			 * @brief Convertit le timestamp en structure tm locale (thread-safe)
			 * @return Structure tm avec date/heure locale du système
			 * @ingroup LogMessageUtils
			 *
			 * @note Utilise localtime_r (POSIX) ou localtime_s (Windows) pour thread-safety
			 * @note La structure retournée est une copie : safe pour usage prolongé
			 * @note Fuseau horaire : celui du système d'exploitation
			 *
			 * @example
			 * @code
			 * tm local = msg.GetLocalTime();
			 * printf("%04d-%02d-%02d %02d:%02d:%02d\n",
			 *        local.tm_year + 1900, local.tm_mon + 1, local.tm_mday,
			 *        local.tm_hour, local.tm_min, local.tm_sec);
			 * @endcode
			 */
			tm GetLocalTime() const;

			/**
			 * @fn GetUTCTime
			 * @brief Convertit le timestamp en structure tm UTC (thread-safe)
			 * @return Structure tm avec date/heure UTC
			 * @ingroup LogMessageUtils
			 *
			 * @note Utilise gmtime_r (POSIX) ou gmtime_s (Windows) pour thread-safety
			 * @note Indépendant du fuseau horaire système : idéal pour logs distribués
			 * @note Format ISO 8601 compatible pour sérialisation
			 *
			 * @example
			 * @code
			 * tm utc = msg.GetUTCTime();
			 * // Format ISO 8601 : 2024-01-15T14:30:45Z
			 * @endcode
			 */
			tm GetUTCTime() const;

			/**
			 * @fn GetMillis
			 * @brief Obtient le timestamp en millisecondes depuis epoch
			 * @return uint64 représentant les millisecondes
			 * @ingroup LogMessageUtils
			 *
			 * @note Précision : perte des nanosecondes/microsecondes sub-millisecondes
			 * @note Utile pour affichage humain ou compatibilité avec APIs millisecondes
			 * @note Overflow : safe jusqu'en ~294 millions d'années après 1970
			 *
			 * @example
			 * @code
			 * uint64 ms = msg.GetMillis();  // ex: 1705329045123
			 * Logger::LogToMetricSystem("log.timestamp.ms", ms);
			 * @endcode
			 */
			uint64 GetMillis() const;

			/**
			 * @fn GetMicros
			 * @brief Obtient le timestamp en microsecondes depuis epoch
			 * @return uint64 représentant les microsecondes
			 * @ingroup LogMessageUtils
			 *
			 * @note Précision : perte des nanosecondes sub-microsecondes uniquement
			 * @note Bon compromis précision/performance pour profiling et métriques
			 * @note Compatible avec la plupart des systèmes de métriques (Prometheus, etc.)
			 *
			 * @example
			 * @code
			 * uint64 us = msg.GetMicros();  // ex: 1705329045123456
			 * Profiler::RecordEvent("log_emitted", us);
			 * @endcode
			 */
			uint64 GetMicros() const;

			/**
			 * @fn GetSeconds
			 * @brief Obtient le timestamp en secondes depuis epoch (avec fraction)
			 * @return double représentant les secondes avec précision nanoseconde
			 * @ingroup LogMessageUtils
			 *
			 * @note Précision : conserve toute la résolution nanoseconde via double
			 * @note Attention aux erreurs d'arrondi float pour comparaisons exactes
			 * @note Format standard pour Unix time et APIs temporelles haute précision
			 *
			 * @example
			 * @code
			 * double seconds = msg.GetSeconds();  // ex: 1705329045.123456789
			 * if (seconds > lastLogTime + 1.0) {  // Plus d'1 seconde écoulée
			 *     // Action throttling
			 * }
			 * @endcode
			 */
			double GetSeconds() const;

	}; // struct NkLogMessage

} // namespace nkentseu

#endif // NKENTSEU_LOGGER_NKLOGMESSAGE_H

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================