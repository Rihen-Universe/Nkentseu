// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkLogLevel.h
// =============================================================================
// Description :
//   Définition des niveaux de log et fonctions utilitaires de conversion.
//
// Caractéristiques :
//  - Énumération fortement typée pour la sécurité des niveaux de log
//  - Fonctions de conversion bidirectionnelles (enum ↔ string)
//  - Support multiplateforme : couleurs ANSI et Windows Console
//  - Intégration avec les macros d'export NKENTSEU_LOGGER_API
//  - Zéro dépendance externe hors NKCore/NkTypes.h
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Date     : 2024-2026
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NkLogLevel.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief NkLogLevel : les niveaux de journal (TRACE à FATAL, OFF) et leur conversion en texte.
 * @ingroup LoggerComponents
 * @note Exemple compilé : Docs/exemples/System/NKLogger/premier_journal.cpp
 * @note Exemple compilé : Docs/exemples/System/NKLogger/niveaux.cpp (les fragments de a_compiler/NkLogLevel.md)
 * @note Exemples non compilés : Docs/exemples/System/NKLogger/a_compiler/NkLogLevel.md (trace des fragments)
 */

#pragma once

#ifndef NKENTSEU_LOGGER_NKLOGLEVEL_H
#define NKENTSEU_LOGGER_NKLOGLEVEL_H

// -------------------------------------------------------------------------
// SECTION 1 : EN-TÊTES ET DÉPENDANCES
// -------------------------------------------------------------------------
// Inclusion des types de base du projet pour uint8 et compatibilité.
// NkLogLevel est un header fondamental : dépendances minimales requises.

#include "NKCore/NkTypes.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKLogger/NkLoggerApi.h"

// -------------------------------------------------------------------------
// SECTION 2 : DÉCLARATION DU NAMESPACE PRINCIPAL
// -------------------------------------------------------------------------
// Tous les symboles du module logger sont encapsulés dans ce namespace
// pour éviter les collisions et organiser l'API publiquement.

namespace nkentseu {

	// ---------------------------------------------------------------------
	// ÉNUMÉRATION : NkLogLevel
	// DESCRIPTION : Niveaux de log disponibles, ordonnés par sévérité
	// ---------------------------------------------------------------------
	/**
	 * @enum NkLogLevel
	 * @brief Niveaux de log hiérarchisés pour le filtrage et l'affichage
	 * @ingroup LoggerTypes
	 *
	 * Les niveaux sont ordonnés par sévérité croissante (0 = plus verbeux).
	 * Cette hiérarchie permet un filtrage efficace : un niveau N affiche
	 * tous les messages de niveau >= N.
	 *
	 * Compatibilité : Inspiré de spdlog/log4j pour familiarité développeur.
	 *
	 * @note NK_LogLevel_Off (7) est une valeur sentinelle pour désactiver tout logging.
	 *
	 * @example
	 * @code
	 * // Filtrage par niveau : afficher uniquement warnings et plus graves
	 * if (currentLevel >= NkLogLevel::NK_LogLevel_Warn) {
	 *     Logger::Log(NkLogLevel::NK_LogLevel_Warn, "Attention requise");
	 * }
	 * @endcode
	 */
	enum class NkLogLevel : uint8 {
		/** @brief Niveau trace - messages de trace très détaillés (développement) */
		NK_LogLevel_Trace = 0,

		/** @brief Niveau debug - messages de débogage technique */
		NK_LogLevel_Debug = 1,

		/** @brief Niveau info - messages informatifs normaux (production) */
		NK_LogLevel_Info = 2,

		/** @brief Niveau warn - messages d'avertissement non bloquants */
		NK_LogLevel_Warn = 3,

		/** @brief Niveau error - erreurs récupérables nécessitant attention */
		NK_LogLevel_Error = 4,

		/** @brief Niveau critical - erreurs critiques impactant une fonctionnalité */
		NK_LogLevel_Critical = 5,

		/** @brief Niveau fatal - erreurs fatales entraînant l'arrêt de l'application */
		NK_LogLevel_Fatal = 6,

		/** @brief Désactivation complète du système de logging */
		NK_LogLevel_Off = 7
	};

	// ---------------------------------------------------------------------
	// SECTION 3 : FONCTIONS UTILITAIRES DE CONVERSION (API PUBLIQUE)
	// ---------------------------------------------------------------------
	/**
	 * @defgroup LogLevelUtils Fonctions Utilitaires NkLogLevel
	 * @brief Fonctions de conversion et d'interrogation des niveaux de log
	 * @ingroup LoggerApi
	 *
	 * Ces fonctions sont thread-safe et sans état interne.
	 * Elles peuvent être appelées depuis n'importe quel contexte.
	 */

	/**
	 * @fn NkLogLevelToString
	 * @brief Convertit un NkLogLevel en chaîne de caractères lisible
	 * @param level Niveau de log à convertir
	 * @return Chaîne statique représentant le niveau (ex: "info", "error")
	 * @ingroup LogLevelUtils
	 *
	 * @note La chaîne retournée est en mémoire statique : ne pas libérer.
	 * @note Retourne "unknown" pour les valeurs hors énumération.
	 *
	 * @example
	 * @code
	 * auto level = NkLogLevel::NK_LogLevel_Warn;
	 * const char* text = NkLogLevelToString(level);  // "warning"
	 * @endcode
	 */
	NKENTSEU_LOGGER_API const char *NkLogLevelToString(NkLogLevel level);

	/**
	 * @fn NkLogLevelToShortString
	 * @brief Convertit un NkLogLevel en chaîne courte (3 caractères majuscules)
	 * @param level Niveau de log à convertir
	 * @return Chaîne statique courte (ex: "INF", "ERR", "WRN")
	 * @ingroup LogLevelUtils
	 *
	 * @note Format optimisé pour l'affichage dans des logs compacts ou tables.
	 * @note La chaîne retournée est en mémoire statique : ne pas libérer.
	 *
	 * @example
	 * @code
	 * // Affichage compact : [INF] Application démarrée
	 * printf("[%s] %s\n", NkLogLevelToShortString(level), message);
	 * @endcode
	 */
	NKENTSEU_LOGGER_API const char *NkLogLevelToShortString(NkLogLevel level);

	/**
	 * @fn NkStringToLogLevel
	 * @brief Convertit une chaîne de caractères en NkLogLevel (case-insensitive)
	 * @param str Chaîne à convertir (ex: "info", "WARNING", "Err")
	 * @return NkLogLevel correspondant, ou NkLogLevel::NK_LogLevel_Info par défaut
	 * @ingroup LogLevelUtils
	 *
	 * @note La comparaison est insensible à la casse : "INFO" == "info" == "Info"
	 * @note Accepte les alias : "warn" et "warning" → NK_LogLevel_Warn
	 * @note Retourne NK_LogLevel_Info pour toute chaîne non reconnue (fail-safe)
	 *
	 * @example
	 * @code
	 * // Parsing depuis configuration utilisateur
	 * const char* configLevel = GetUserConfig("log_level");  // "error"
	 * auto level = NkStringToLogLevel(configLevel);  // NkLogLevel::NK_LogLevel_Error
	 * @endcode
	 */
	NKENTSEU_LOGGER_API NkLogLevel NkStringToLogLevel(const char *str);

	/**
	 * @fn NkShortStringToLogLevel
	 * @brief Convertit une chaîne courte (3 lettres) en NkLogLevel
	 * @param str Chaîne courte à convertir (ex: "INF", "ERR", "WRN")
	 * @return NkLogLevel correspondant, ou NkLogLevel::NK_LogLevel_Info par défaut
	 * @ingroup LogLevelUtils
	 *
	 * @note La comparaison est sensible à la casse : utiliser majuscules uniquement
	 * @note Plus rapide que NkStringToLogLevel pour les formats compacts
	 * @note Retourne NK_LogLevel_Info pour toute chaîne non reconnue (fail-safe)
	 *
	 * @example
	 * @code
	 * // Parsing depuis format binaire ou protocole réseau
	 * char shortCode[4] = "CRT";
	 * auto level = NkShortStringToLogLevel(shortCode);  // NkLogLevel::NK_LogLevel_Critical
	 * @endcode
	 */
	NKENTSEU_LOGGER_API NkLogLevel NkShortStringToLogLevel(const char *str);

	/**
	 * @fn NkLogLevelToANSIColor
	 * @brief Obtient le code couleur ANSI pour l'affichage console Unix/Linux
	 * @param level Niveau de log pour lequel obtenir la couleur
	 * @return Séquence d'échappement ANSI (ex: "\033[32m" pour vert)
	 * @ingroup LogLevelUtils
	 *
	 * @note Retourne "\033[0m" (reset) pour les niveaux non colorés ou inconnus
	 * @note À combiner avec la sortie console : printf("%s%s\033[0m\n", color, msg)
	 * @note Compatible avec la plupart des terminaux modernes (xterm, gnome-terminal, etc.)
	 *
	 * @example
	 * @code
	 * // Affichage coloré en console Linux/macOS
	 * const char* color = NkLogLevelToANSIColor(NkLogLevel::NK_LogLevel_Error);
	 * printf("%s[ERROR] %s\033[0m\n", color, errorMessage);
	 * @endcode
	 */
	NKENTSEU_LOGGER_API const char *NkLogLevelToANSIColor(NkLogLevel level);

	/**
	 * @fn NkLogLevelToWindowsColor
	 * @brief Obtient le code couleur Windows Console pour l'affichage natif
	 * @param level Niveau de log pour lequel obtenir la couleur
	 * @return Attribut de couleur Windows (WORD, 16 bits)
	 * @ingroup LogLevelUtils
	 *
	 * @note Format compatible avec SetConsoleTextAttribute() de l'API Win32
	 * @note Les bits hauts (4-7) définissent le fond, les bits bas (0-3) le texte
	 * @note Retourne 0x07 (gris sur noir) pour les niveaux non colorés ou inconnus
	 *
	 * @example
	 * @code
	 * // Affichage coloré en console Windows
	 * #ifdef NKENTSEU_PLATFORM_WINDOWS
	 *     HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
	 *     WORD color = NkLogLevelToWindowsColor(NkLogLevel::NK_LogLevel_Warn);
	 *     SetConsoleTextAttribute(hConsole, color);
	 *     printf("[WARNING] %s\n", message);
	 *     SetConsoleTextAttribute(hConsole, 0x07);  // Reset
	 * #endif
	 * @endcode
	 */
	NKENTSEU_LOGGER_API uint16 NkLogLevelToWindowsColor(NkLogLevel level);

	/**
	 * @fn NkLogLevelIsEnabled
	 * @brief Vérifie si un niveau de log est activé pour un seuil donné
	 * @param level Niveau de log à tester
	 * @param threshold Seuil d'activation minimal (ex: NK_LogLevel_Info)
	 * @return true si level >= threshold, false sinon
	 * @ingroup LogLevelUtils
	 *
	 * @note Fonction inline optimisée pour les checks fréquents dans le chemin critique
	 * @note Permet d'éviter la construction de messages de log inutiles
	 *
	 * @example
	 * @code
	 * // Éviter un calcul coûteux si le niveau debug n'est pas activé
	 * if (NkLogLevelIsEnabled(NkLogLevel::NK_LogLevel_Debug, currentThreshold)) {
	 *     Logger::Log(NkLogLevel::NK_LogLevel_Debug, ComputeExpensiveDebugInfo());
	 * }
	 * @endcode
	 */
	NKENTSEU_LOGGER_API_INLINE bool NkLogLevelIsEnabled(NkLogLevel level, NkLogLevel threshold);

} // namespace nkentseu

// -------------------------------------------------------------------------
// SECTION 4 : IMPLÉMENTATIONS INLINE (HEADER-ONLY COMPATIBLE)
// -------------------------------------------------------------------------
// Ces fonctions sont définies inline pour permettre l'optimisation
// tout en restant compatibles avec le mode header-only.

namespace nkentseu {

	NKENTSEU_LOGGER_API_INLINE bool NkLogLevelIsEnabled(NkLogLevel level, NkLogLevel threshold) {
		return static_cast<uint8>(level) >= static_cast<uint8>(threshold);
	}

} // namespace nkentseu

#endif // NKENTSEU_LOGGER_NKLOGLEVEL_H

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================