<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkLogMessage.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/System/NKLogger/src/NKLogger/NkLogMessage.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

Ce fichier définit la structure NkLogMessage pour encapsuler les messages
de log avec leurs métadonnées complètes.

## Exemple 1 : Construction et usage basique

**Compilés le 25/12/2026 : `../message_journal.cpp`** (sortie vérifiée par `../message_journal.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

- Le namespace `nkentseu::logger` et `nkentseu::core::NkString/NkVector`, `Logger::Submit`, `NkString::Format` à accolades, `NkVector::IsEmpty`, `std::move`, `printf`/`<cstdio>`, `NKSerialization/NkBinaryWriter.h` (non lié au module) ne sont pas utilisables : tout est dans `nkentseu`, `NkString::Format` est de style printf, `NkVector::Empty()`, `traits::NkMove`, `NkPrintln`, un tampon d'octets écrit à la main (exemple 6).
- Mesuré : `timestamp` est en NANOsecondes depuis 1970 (`GetMillis()` vaut `timestamp / 1000000`) , comme le dit le commentaire de l'en-tête ; un instant écrit à la main doit donc être en nanosecondes. `StartsWith(NkString)` est ambigu : passer `CStr()`.
- `NkLogMessage` est constructible avec `(niveau, texte, nomDuLogger)` et `(niveau, texte, fichier, ligne, fonction[, nomDuLogger])` ; `Reset()` rend un message neuf, `IsValid()` demande un texte non vide. Le constructeur par défaut recalcule l'instant et l'identifiant de fil.

```cpp fragment
#include <NKLogger/NkLogMessage.h>

void LogApplicationStart() {
	using namespace nkentseu::logger;

	// Construction minimale : niveau + message
	NkLogMessage startupMsg(NkLogLevel::NK_LogLevel_Info, "Application v2.1.0 started");

	// Vérification de validité avant traitement
	if (startupMsg.IsValid()) {
		Logger::Submit(startupMsg);
	}

	// Accès aux métadonnées auto-générées
	uint64 timestamp = startupMsg.GetMillis();
	uint32 threadId = startupMsg.threadId;
}
```

## Exemple 2 : Construction avec métadonnées de debug (macros)

```cpp fragment
#include <NKLogger/NkLogMessage.h>

// Macro utilitaire pour simplifier la construction avec source info
#define NK_LOG_MSG(level, msg) \
	nkentseu::logger::NkLogMessage( \
		level, \
		msg, \
		__FILE__, \
		__LINE__, \
		__FUNCTION__ \
	)

void ProcessNetworkPacket(const uint8* data, size_t size) {
	using namespace nkentseu::logger;

	// Log de debug avec localisation source automatique
	NkLogMessage dbgMsg = NK_LOG_MSG(
		NkLogLevel::NK_LogLevel_Debug,
		nkentseu::core::NkString::Format("Packet received: %zu bytes", size)
	);

	// Ajout manuel de métadonnées contextuelles
	dbgMsg.loggerName = "nkentseu.network";
	dbgMsg.threadName = "NetworkIO";

	Logger::Submit(dbgMsg);
}
```

## Exemple 3 : Conversion temporelle pour affichage formaté

```cpp fragment
#include <NKLogger/NkLogMessage.h>
#include <cstdio>

void FormatLogForConsole(const nkentseu::logger::NkLogMessage& msg) {
	using namespace nkentseu::logger;

	// Récupération de l'heure locale pour affichage utilisateur
	tm local = msg.GetLocalTime();

	// Formatage style journal : [2024-01-15 14:30:45] [INF] Message
	printf("[%04d-%02d-%02d %02d:%02d:%02d] [%s] %s\n",
		local.tm_year + 1900,
		local.tm_mon + 1,
		local.tm_mday,
		local.tm_hour,
		local.tm_min,
		local.tm_sec,
		NkLogLevelToShortString(msg.level),
		msg.message.CStr()  // Conversion NkString → const char*
	);
}

void FormatLogForJSON(const nkentseu::logger::NkLogMessage& msg) {
	// Format JSON pour ingestion dans système de métriques
	printf(
		"{\"timestamp\":%.3f,\"level\":\"%s\",\"thread\":%u,\"message\":\"%s\"}\n",
		msg.GetSeconds(),
		NkLogLevelToString(msg.level),
		msg.threadId,
		msg.message.CStr()
	);
}
```

## Exemple 4 : Pooling de messages pour haute performance

```cpp fragment
#include <NKLogger/NkLogMessage.h>
#include <NKContainers/Vector/NkVector.h>

class LogMessagePool {
public:
	// Acquisition d'un message depuis le pool (ou création si vide)
	nkentseu::logger::NkLogMessage Acquire() {
		if (m_pool.IsEmpty()) {
			return nkentseu::logger::NkLogMessage();  // Construction neuve
		}
		nkentseu::logger::NkLogMessage msg = m_pool.Back();
		m_pool.PopBack();
		msg.Reset();  // Réinitialisation pour réutilisation
		return msg;
	}

	// Retour d'un message au pool après traitement
	void Release(nkentseu::logger::NkLogMessage&& msg) {
		msg.Reset();  // Nettoyage avant stockage
		m_pool.PushBack(std::move(msg));
	}

	// Pré-allocation pour éviter les allocations dynamiques en runtime
	void Reserve(size_t capacity) {
		m_pool.Reserve(capacity);
		for (size_t i = 0; i < capacity; ++i) {
			m_pool.PushBack(nkentseu::logger::NkLogMessage());
		}
	}

private:
	nkentseu::core::NkVector<nkentseu::logger::NkLogMessage> m_pool;
};

// Usage dans un logger asynchrone haute performance
void AsyncLogger::WorkerThread() {
	LogMessagePool pool;
	pool.Reserve(256);  // Pré-allouer 256 messages

	while (m_running) {
		auto msg = pool.Acquire();  // Zero-allocation si pool non vide

		// ... traitement du message ...

		pool.Release(std::move(msg));  // Retour au pool pour réutilisation
	}
}
```

## Exemple 5 : Filtrage et validation avant traitement

```cpp fragment
#include <NKLogger/NkLogMessage.h>

class LogFilter {
public:
	// Filtre par niveau minimal
	bool PassesLevelFilter(const nkentseu::logger::NkLogMessage& msg) const {
		return static_cast<uint8>(msg.level) >= static_cast<uint8>(m_minLevel);
	}

	// Filtre par nom de logger (wildcard simple)
	bool PassesNameFilter(const nkentseu::logger::NkLogMessage& msg) const {
		if (m_loggerFilter.Empty()) {
			return true;  // Aucun filtre : tout passe
		}
		return msg.loggerName.StartsWith(m_loggerFilter);
	}

	// Filtre combiné avec validation de base
	bool ShouldProcess(const nkentseu::logger::NkLogMessage& msg) const {
		return msg.IsValid()
			&& PassesLevelFilter(msg)
			&& PassesNameFilter(msg);
	}

	void SetMinLevel(nkentseu::logger::NkLogLevel level) {
		m_minLevel = level;
	}

	void SetLoggerFilter(const nkentseu::core::NkString& prefix) {
		m_loggerFilter = prefix;
	}

private:
	nkentseu::logger::NkLogLevel m_minLevel = nkentseu::logger::NkLogLevel::NK_LogLevel_Info;
	nkentseu::core::NkString m_loggerFilter;
};

// Usage dans un backend de logging
void FileBackend::Write(const nkentseu::logger::NkLogMessage& msg) {
	static LogFilter filter;  // Filtre global configurable

	if (!filter.ShouldProcess(msg)) {
		return;  // Message filtré : aucun I/O coûteux
	}

	// ... écriture sur disque uniquement si message validé ...
}
```

## Exemple 6 : Sérialisation pour transport réseau ou stockage

```cpp fragment
#include <NKLogger/NkLogMessage.h>
#include <NKSerialization/NkBinaryWriter.h>

// Sérialisation binaire compacte pour transmission réseau
void SerializeLogMessage(
	const nkentseu::logger::NkLogMessage& msg,
	nkentseu::serialization::NkBinaryWriter& writer
) {
	using namespace nkentseu::logger;

	// En-tête fixe : champs scalaires en premier pour alignement
	writer.WriteUint64(msg.timestamp);
	writer.WriteUint32(msg.threadId);
	writer.WriteUint8(static_cast<uint8>(msg.level));
	writer.WriteUint32(msg.sourceLine);

	// Champs variables : NkString avec préfixe longueur
	writer.WriteString(msg.message);
	writer.WriteString(msg.loggerName);
	writer.WriteString(msg.threadName);
	writer.WriteString(msg.sourceFile);
	writer.WriteString(msg.functionName);
}

// Désérialisation avec validation
bool DeserializeLogMessage(
	nkentseu::logger::NkLogMessage& msg,
	nkentseu::serialization::NkBinaryReader& reader
) {
	using namespace nkentseu::logger;

	// Lecture des champs scalaires
	if (!reader.ReadUint64(msg.timestamp)) return false;
	if (!reader.ReadUint32(msg.threadId)) return false;

	uint8 levelRaw = 0;
	if (!reader.ReadUint8(levelRaw)) return false;
	msg.level = static_cast<NkLogLevel>(levelRaw);

	if (!reader.ReadUint32(msg.sourceLine)) return false;

	// Lecture des champs string avec validation
	if (!reader.ReadString(msg.message)) return false;
	if (!reader.ReadString(msg.loggerName)) return false;
	if (!reader.ReadString(msg.threadName)) return false;
	if (!reader.ReadString(msg.sourceFile)) return false;
	if (!reader.ReadString(msg.functionName)) return false;

	// Validation post-désérialisation
	return msg.IsValid();
}
```

NOTES DE MAINTENANCE ET BONNES PRATIQUES
```cpp fragment
1. AJOUT DE NOUVEAUX CHAMPS :
   - Placer les champs scalaires avant les NkString pour alignement mémoire
   - Mettre à jour tous les constructeurs pour initialiser le nouveau champ
   - Documenter le champ avec Doxygen et l'ajouter au bon @defgroup
   - Vérifier l'impact sur la taille de la structure (cache locality)

2. OPTIMISATIONS MÉMOIRE :
   - Utiliser NKLOGGER_DISABLE_SOURCE_INFO en production pour exclure
	 sourceFile/sourceLine/functionName si non nécessaires
   - Envisager NkStringView pour les champs en lecture seule si lifetime garantie
   - Pooling recommandé pour les loggers haute fréquence (>10k msg/s)

3. THREAD-SAFETY :
   - NkLogMessage est copyable/movable mais pas thread-safe par défaut
   - Si partagé entre threads : utiliser copie ou synchronisation externe
   - Les méthodes const sont safe pour lecture concurrente

4. COMPATIBILITÉ ABI :
   - Ne jamais réordonner les champs publics d'une structure exportée
   - Ajouter les nouveaux champs à la fin pour préserver l'offset des existants
   - Utiliser static_assert(sizeof(NkLogMessage) == expected) pour détection de break

5. INTERNATIONALISATION :
   - Le champ message supporte UTF-8 via NkString
   - Les métadonnées (fichier, fonction) restent en ASCII pour compatibilité tooling
   - Pour UI localisée : traduire au niveau du formatter, pas dans NkLogMessage
```
