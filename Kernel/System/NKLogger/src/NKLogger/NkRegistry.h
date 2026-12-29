/**
 * @file NkRegistry.h
 * @brief Le registre global des journaux : création, recherche par nom, journal par défaut, niveau et motif communs.
 * @details Registre global des loggers (similaire à spdlog).
 * @ingroup LoggerComponents
 * @note Exemple compilé : Docs/exemples/System/NKLogger/global_et_registre.cpp
 * @note Exemple compilé : Docs/exemples/System/NKLogger/registre.cpp (les fragments de a_compiler/NkRegistry.md)
 * @note Exemples non compilés : Docs/exemples/System/NKLogger/a_compiler/NkRegistry.md (trace des fragments)
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKLOGGER_NKREGISTRY_H__
#define __NKENTSEU_NKLOGGER_NKREGISTRY_H__

#include "NKLogger/NkLoggerApi.h"
#include "NKLogger/NkLogger.h"
#include "NKThreading/NkMutex.h"

#include "NKContainers/String/NkString.h"
#include "NKContainers/String/NkStringAlgorithms.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/Heterogeneous/NkPair.h"
#include "NKMemory/NkSharedPtr.h"

// -----------------------------------------------------------------------------
// NAMESPACE: nkentseu::logger
// -----------------------------------------------------------------------------
namespace nkentseu {

	// -------------------------------------------------------------------------
	// CLASSE: NkRegistry
	// DESCRIPTION: Registre global singleton pour la gestion des loggers
	// -------------------------------------------------------------------------
	/**
	 * @class NkRegistry
	 * @brief Registre global (singleton) des loggers : création, recherche par nom, logger par défaut, niveau et motif
	 * globaux
	 * @note Règle de fil : les méthodes qui gèrent les loggers et la configuration globale verrouillent mMutex. Shutdown
	 *       écrit l'indicateur d'initialisation hors verrou, et CreateDefaultLogger lit le niveau et le motif globaux et
	 *       écrit le logger par défaut hors verrou : ces deux-là se font sans autre fil sur le registre.
	 */
	class NKENTSEU_LOGGER_API NkRegistry {
		public:
			// ---------------------------------------------------------------------
			// MÉTHODES STATIQUES (SINGLETON)
			// ---------------------------------------------------------------------

			/**
			 * @fn Instance
			 * @brief Obtient l'instance singleton du registre
			 * @return Référence à l'instance du registre
			 */
			static NkRegistry &Instance();

			/**
			 * @fn Initialize
			 * @brief Initialise le registre avec des paramètres par défaut
			 */
			static void Initialize();

			/**
			 * @fn Shutdown
			 * @brief Nettoie le registre (détruit tous les loggers)
			 */
			static void Shutdown();

			// ---------------------------------------------------------------------
			// GESTION DES LOGGERS
			// ---------------------------------------------------------------------

			/**
			 * @fn Register
			 * @brief Enregistre un logger dans le registre
			 * @param logger NkLogger à enregistrer
			 * @return true si enregistré, false si nom déjà existant
			 */
			bool Register(memory::NkSharedPtr<NkLogger> logger);

			/**
			 * @fn Unregister
			 * @brief Désenregistre un logger du registre
			 * @param name Nom du logger à désenregistrer
			 * @return true si désenregistré, false si non trouvé
			 */
			bool Unregister(const NkString &name);

			/**
			 * @fn Get
			 * @brief Obtient un logger par son nom
			 * @param name Nom du logger
			 * @return Pointeur vers le logger, nullptr si non trouvé
			 */
			memory::NkSharedPtr<NkLogger> Get(const NkString &name);

			/**
			 * @fn GetOrCreate
			 * @brief Obtient un logger par son nom (crée si non existant)
			 * @param name Nom du logger
			 * @return Pointeur vers le logger (existant ou nouvellement créé)
			 */
			memory::NkSharedPtr<NkLogger> GetOrCreate(const NkString &name);

			/**
			 * @fn Exists
			 * @brief Vérifie si un logger existe
			 * @param name Nom du logger
			 * @return true si existe, false sinon
			 */
			bool Exists(const NkString &name) const;

			/**
			 * @fn Clear
			 * @brief Supprime tous les loggers du registre
			 */
			void Clear();

			/**
			 * @fn GetLoggerNames
			 * @brief Obtient la liste de tous les noms de loggers
			 * @return Vecteur des noms de loggers
			 */
			NkVector<NkString> GetLoggerNames() const;

			/**
			 * @fn GetLoggerCount
			 * @brief Obtient le nombre de loggers enregistrés
			 * @return Nombre de loggers
			 */
			usize GetLoggerCount() const;

			// ---------------------------------------------------------------------
			// CONFIGURATION GLOBALE
			// ---------------------------------------------------------------------

			/**
			 * @fn SetGlobalLevel
			 * @brief Définit le niveau de log global
			 * @param level Niveau de log global
			 */
			void SetGlobalLevel(NkLogLevel level);

			/**
			 * @fn GetGlobalLevel
			 * @brief Obtient le niveau de log global
			 * @return Niveau de log global
			 */
			NkLogLevel GetGlobalLevel() const;

			/**
			 * @fn SetGlobalPattern
			 * @brief Définit le pattern global
			 * @param pattern Pattern de formatage global
			 */
			void SetGlobalPattern(const NkString &pattern);

			/**
			 * @fn GetGlobalPattern
			 * @brief Obtient le pattern global
			 * @return Pattern de formatage global
			 */
			NkString GetGlobalPattern() const;

			/**
			 * @fn FlushAll
			 * @brief Force le flush de tous les loggers
			 */
			void FlushAll();

			/**
			 * @fn SetDefaultLogger
			 * @brief Définit le logger par défaut
			 * @param logger NkLogger par défaut
			 */
			void SetDefaultLogger(memory::NkSharedPtr<NkLogger> logger);

			/**
			 * @fn GetDefaultLogger
			 * @brief Obtient le logger par défaut
			 * @return Pointeur vers le logger par défaut
			 */
			memory::NkSharedPtr<NkLogger> GetDefaultLogger();

			/**
			 * @fn CreateDefaultLogger
			 * @brief Crée un logger par défaut avec console sink
			 * @return Pointeur vers le nouveau logger par défaut
			 */
			memory::NkSharedPtr<NkLogger> CreateDefaultLogger();

		private:
			// ---------------------------------------------------------------------
			// CONSTRUCTEURS PRIVÉS (SINGLETON)
			// ---------------------------------------------------------------------

			/**
			 * @brief Constructeur privé (singleton)
			 */
			NkRegistry();

			/**
			 * @brief Destructeur privé
			 */
			~NkRegistry();

			/**
			 * @brief Constructeur de copie supprimé
			 */
			NkRegistry(const NkRegistry &) = delete;

			/**
			 * @brief Opérateur d'affectation supprimé
			 */
			NkRegistry &operator=(const NkRegistry &) = delete;

			// ---------------------------------------------------------------------
			// VARIABLES MEMBRE PRIVÉES
			// ---------------------------------------------------------------------

			/** Map des loggers par nom */
			NkVector<NkPair<NkString, memory::NkSharedPtr<NkLogger>>> mLoggers;

			/** NkLogger par défaut */
			memory::NkSharedPtr<NkLogger> mDefaultLogger;

			/** Niveau de log global */
			NkLogLevel mGlobalLevel;

			/** Pattern global */
			NkString mGlobalPattern;

			/** Mutex pour la synchronisation thread-safe */
			mutable threading::NkMutex mMutex;

			/** Indicateur d'initialisation */
			bool mInitialized;
	};

	// -------------------------------------------------------------------------
	// FONCTIONS UTILITAIRES GLOBALES
	// -------------------------------------------------------------------------

	/**
	 * @fn GetLogger
	 * @brief Obtient un logger par son nom
	 * @param name Nom du logger
	 * @return Pointeur vers le logger
	 */
	NKENTSEU_LOGGER_API memory::NkSharedPtr<NkLogger> GetLogger(const NkString &name);

	/**
	 * @fn GetDefaultLogger
	 * @brief Obtient le logger par défaut
	 * @return Pointeur vers le logger par défaut
	 */
	NKENTSEU_LOGGER_API memory::NkSharedPtr<NkLogger> GetDefaultLogger();

	/**
	 * @fn CreateLogger
	 * @brief Crée un logger avec un nom spécifique
	 * @param name Nom du logger
	 * @return Nouveau logger
	 */
	NKENTSEU_LOGGER_API memory::NkSharedPtr<NkLogger> CreateLogger(const NkString &name);

	/**
	 * @fn DropAll
	 * @brief Supprime tous les loggers
	 */
	NKENTSEU_LOGGER_API void DropAll();

	/**
	 * @fn Drop
	 * @brief Supprime un logger spécifique
	 * @param name Nom du logger à supprimer
	 */
	NKENTSEU_LOGGER_API void Drop(const NkString &name);

} // namespace nkentseu

#endif // __NKENTSEU_NKLOGGER_NKREGISTRY_H__
