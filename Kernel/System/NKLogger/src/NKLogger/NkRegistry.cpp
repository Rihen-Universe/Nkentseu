// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkRegistry.cpp
// =============================================================================
// Description :
//   Implémentation du registre global des loggers.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Date     : 2026
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#include "NKLogger/NkRegistry.h"
#include "NKLogger/Sinks/NkConsoleSink.h"

#include "NKContainers/String/NkString.h"
#include "NKContainers/String/NkStringAlgorithms.h"

// -----------------------------------------------------------------------------
// NAMESPACE: nkentseu::logger
// -----------------------------------------------------------------------------
namespace nkentseu {

	namespace {
		using NkLoggerEntry = NkPair<NkString, memory::NkSharedPtr<NkLogger>>;

		static usize NkFindLoggerIndex(const NkVector<NkLoggerEntry> &loggers, const NkString &name) {
			for (usize i = 0; i < loggers.Size(); ++i) {
				if (loggers[i].First == name) {
					return i;
				}
			}
			return static_cast<usize>(-1);
		}
	} // namespace

	// -------------------------------------------------------------------------
	// IMPLÉMENTATION DE NkRegistry
	// -------------------------------------------------------------------------

	/**
	 * @brief Constructeur privé
	 */
	NkRegistry::NkRegistry()
		: mGlobalLevel(NkLogLevel::NK_LogLevel_Info), mGlobalPattern(NkLoggerFormatter::NK_DEFAULT_PATTERN),
		  mInitialized(false) {
	}

	/**
	 * @brief Destructeur privé
	 */
	NkRegistry::~NkRegistry() {
		Clear();
	}

	/**
	 * @brief Obtient l'instance singleton du registre
	 */
	NkRegistry &NkRegistry::Instance() {
		static NkRegistry instance;
		return instance;
	}

	/**
	 * @brief Initialise le registre avec des paramètres par défaut
	 */
	void NkRegistry::Initialize() {
		auto &instance = Instance();

		// Le verrou n'est pas tenu pendant CreateDefaultLogger() : il appelle Register(), qui prend le même verrou (non
		// récursif) et interbloquait le fil. On réserve l'initialisation sous verrou, puis on crée le logger hors
		// verrou.
		{
			threading::NkScopedLockMutex lock(instance.mMutex);
			if (instance.mInitialized) {
				return;
			}
			instance.mInitialized = true;
		}
		instance.CreateDefaultLogger();
	}

	/**
	 * @brief Nettoie le registre (détruit tous les loggers)
	 */
	void NkRegistry::Shutdown() {
		auto &instance = Instance();
		instance.Clear();
		instance.mInitialized = false;
	}

	/**
	 * @brief Enregistre un logger dans le registre
	 */
	bool NkRegistry::Register(memory::NkSharedPtr<NkLogger> logger) {
		if (!logger.IsValid())
			return false;

		threading::NkScopedLockMutex lock(mMutex);
		NkString name = logger->GetName();
		if (NkFindLoggerIndex(mLoggers, name) != static_cast<usize>(-1)) {
			return false; // Nom déjà existant
		}

		mLoggers.PushBack(NkLoggerEntry(name, logger));
		return true;
	}

	/**
	 * @brief Désenregistre un logger du registre
	 */
	bool NkRegistry::Unregister(const NkString &name) {
		threading::NkScopedLockMutex lock(mMutex);
		const usize index = NkFindLoggerIndex(mLoggers, name);
		if (index != static_cast<usize>(-1)) {
			mLoggers.Erase(mLoggers.begin() + index);
			return true;
		}

		return false;
	}

	/**
	 * @brief Obtient un logger par son nom
	 */
	memory::NkSharedPtr<NkLogger> NkRegistry::Get(const NkString &name) {
		threading::NkScopedLockMutex lock(mMutex);
		const usize index = NkFindLoggerIndex(mLoggers, name);
		if (index != static_cast<usize>(-1)) {
			return mLoggers[index].Second;
		}

		return memory::NkSharedPtr<NkLogger>();
	}

	/**
	 * @brief Obtient un logger par son nom (crée si non existant)
	 */
	memory::NkSharedPtr<NkLogger> NkRegistry::GetOrCreate(const NkString &name) {
		threading::NkScopedLockMutex lock(mMutex);
		const usize index = NkFindLoggerIndex(mLoggers, name);
		if (index != static_cast<usize>(-1)) {
			return mLoggers[index].Second;
		}

		// Création d'un nouveau logger
		auto logger = memory::NkMakeShared<NkLogger>(name);
		logger->SetLevel(mGlobalLevel);
		logger->SetPattern(mGlobalPattern);

		mLoggers.PushBack(NkLoggerEntry(name, logger));
		return logger;
	}

	/**
	 * @brief Vérifie si un logger existe
	 */
	bool NkRegistry::Exists(const NkString &name) const {
		threading::NkScopedLockMutex lock(mMutex);
		return NkFindLoggerIndex(mLoggers, name) != static_cast<usize>(-1);
	}

	/**
	 * @brief Supprime tous les loggers du registre
	 */
	void NkRegistry::Clear() {
		threading::NkScopedLockMutex lock(mMutex);
		mLoggers.Clear();
		mDefaultLogger.Reset();
	}

	/**
	 * @brief Obtient la liste de tous les noms de loggers
	 */
	NkVector<NkString> NkRegistry::GetLoggerNames() const {
		threading::NkScopedLockMutex lock(mMutex);
		NkVector<NkString> names;
		names.Reserve(mLoggers.Size());

		for (const auto &pair : mLoggers) {
			names.PushBack(pair.First);
		}

		return names;
	}

	/**
	 * @brief Obtient le nombre de loggers enregistrés
	 */
	usize NkRegistry::GetLoggerCount() const {
		threading::NkScopedLockMutex lock(mMutex);
		return mLoggers.Size();
	}

	/**
	 * @brief Définit le niveau de log global
	 */
	void NkRegistry::SetGlobalLevel(NkLogLevel level) {
		threading::NkScopedLockMutex lock(mMutex);
		mGlobalLevel = level;

		// Appliquer à tous les loggers existants
		for (auto &pair : mLoggers) {
			if (pair.Second.IsValid()) {
				pair.Second->SetLevel(level);
			}
		}
	}

	/**
	 * @brief Obtient le niveau de log global
	 */
	NkLogLevel NkRegistry::GetGlobalLevel() const {
		threading::NkScopedLockMutex lock(mMutex);
		return mGlobalLevel;
	}

	/**
	 * @brief Définit le pattern global
	 */
	void NkRegistry::SetGlobalPattern(const NkString &pattern) {
		threading::NkScopedLockMutex lock(mMutex);
		mGlobalPattern = pattern;

		// Appliquer à tous les loggers existants
		for (auto &pair : mLoggers) {
			if (pair.Second.IsValid()) {
				pair.Second->SetPattern(pattern);
			}
		}
	}

	/**
	 * @brief Obtient le pattern global
	 */
	NkString NkRegistry::GetGlobalPattern() const {
		threading::NkScopedLockMutex lock(mMutex);
		return mGlobalPattern;
	}

	/**
	 * @brief Force le flush de tous les loggers
	 */
	void NkRegistry::FlushAll() {
		threading::NkScopedLockMutex lock(mMutex);

		for (auto &pair : mLoggers) {
			if (pair.Second.IsValid()) {
				pair.Second->Flush();
			}
		}
	}

	/**
	 * @brief Définit le logger par défaut
	 */
	void NkRegistry::SetDefaultLogger(memory::NkSharedPtr<NkLogger> logger) {
		threading::NkScopedLockMutex lock(mMutex);
		mDefaultLogger = logger;

		// S'assurer qu'il est aussi dans le registre
		if (logger.IsValid() && NkFindLoggerIndex(mLoggers, logger->GetName()) == static_cast<usize>(-1)) {
			mLoggers.PushBack(NkLoggerEntry(logger->GetName(), logger));
		}
	}

	/**
	 * @brief Obtient le logger par défaut
	 */
	memory::NkSharedPtr<NkLogger> NkRegistry::GetDefaultLogger() {
		{
			threading::NkScopedLockMutex lock(mMutex);
			if (mDefaultLogger.IsValid()) {
				return mDefaultLogger;
			}
		}
		return CreateDefaultLogger();
	}

	/**
	 * @brief Crée un logger par défaut avec console sink
	 */
	memory::NkSharedPtr<NkLogger> NkRegistry::CreateDefaultLogger() {
		auto logger = memory::NkMakeShared<NkLogger>("default");

		logger->SetLevel(mGlobalLevel);
		logger->SetPattern(mGlobalPattern);

		// Ajouter un sink console par défaut
		memory::NkSharedPtr<NkISink> consoleSink(new NkConsoleSink());
		logger->AddSink(consoleSink);

		// Enregistrer le logger
		Register(logger);
		mDefaultLogger = logger;

		return logger;
	}

	// -------------------------------------------------------------------------
	// FONCTIONS UTILITAIRES GLOBALES
	// -------------------------------------------------------------------------

	/**
	 * @brief Obtient un logger par son nom
	 */
	memory::NkSharedPtr<NkLogger> GetLogger(const NkString &name) {
		return NkRegistry::Instance().Get(name);
	}

	/**
	 * @brief Obtient le logger par défaut
	 */
	memory::NkSharedPtr<NkLogger> GetDefaultLogger() {
		return NkRegistry::Instance().GetDefaultLogger();
	}

	/**
	 * @brief Crée un logger avec un nom spécifique
	 */
	memory::NkSharedPtr<NkLogger> CreateLogger(const NkString &name) {
		auto &registry = NkRegistry::Instance();
		return registry.GetOrCreate(name);
	}

	/**
	 * @brief Supprime tous les loggers
	 */
	void DropAll() {
		NkRegistry::Instance().Clear();
	}

	/**
	 * @brief Supprime un logger spécifique
	 */
	void Drop(const NkString &name) {
		NkRegistry::Instance().Unregister(name);
	}
} // namespace nkentseu
