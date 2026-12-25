<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkRotatingFileSink.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/System/NKLogger/src/NKLogger/Sinks/NkRotatingFileSink.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

Ce fichier fournit l'implémentation de sink avec rotation automatique.
Il combine persistance fichier et gestion d'historique pour production.

## Exemple 1 : Configuration basique avec rotation

**Compilés le 25/12/2026 : `../fichier_tournant.cpp`** (sortie vérifiée par `../fichier_tournant.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

- `NkLog::Instance().AddSink`, `NkConfig.h`/`core::Config`, `NkLogLevelFromString` (le nom réel est `NkStringToLogLevel`), `NkFileExists`/`NkFileDelete`, `NkString(200, 'X')`, gtest n'existent pas ou ne compilent pas : `NkFile` (NKFileSystem), `NkString::Append`, des réglages déjà lus. `NkString::Format` est de style printf (`"%d"`), pas à accolades.
- Mesuré : avec `NkRotatingFileSink(chemin, taille, 3)` on obtient le fichier courant plus `.0`, `.1`, `.2` (`.0` la plus récente), soit `maxFiles` sauvegardes ; une rotation manuelle (`Rotate()`) fait du fichier courant `.0`.
- Exemple 2 : le fragment cherchait le sink dans le logger par une boucle vide (« suppose un accès direct ») ; il suffit de garder le pointeur du sink. Exemple 4 : le format `{3:.1}` du fragment compte des chiffres significatifs (voir la page NkLog) : l'exemple calcule des entiers.
- Exemple 6 : `m_CurrentSize` n'existe pas et `CheckRotation()` est PRIVÉE dans `NkRotatingFileSink` (l'appeler, comme le faisait le fragment, ne compile pas) ; seul `Log()` est redéfinissable. `GetFileSize()` (héritée de `NkFileSink`) interroge le disque à chaque appel.

```cpp fragment
#include <NKLogger/Sinks/NkRotatingFileSink.h>

void SetupRotatingLogging() {
	// Rotation à 100 MB, conservation de 10 fichiers historiques
	auto rotatingSink = nkentseu::memory::NkMakeShared<nkentseu::NkRotatingFileSink>(
		"logs/app.log",              // Chemin de base
		100 * 1024 * 1024,           // 100 MB max par fichier
		10                           // Conserver .0 à .9
	);

	// Configuration optionnelle
	rotatingSink->SetLevel(nkentseu::NkLogLevel::NK_LogLevel_Info);
	rotatingSink->SetPattern("[%Y-%m-%d %H:%M:%S] [%L] %v");

	// Ajout au logger global
	nkentseu::NkLog::Instance().AddSink(rotatingSink);

	// Logging normal : rotation automatique quand taille atteinte
	logger.Info("Application started with rotating file logging");
}
```

## Exemple 2 : Rotation manuelle avant opération critique

```cpp fragment
#include <NKLogger/Sinks/NkRotatingFileSink.h>

void PreDeploymentLogRotation() {
	auto& logger = nkentseu::NkLog::Instance();

	// Recherche du sink rotatif parmi les sinks configurés
	nkentseu::NkRotatingFileSink* rotatingSink = nullptr;
	for (usize i = 0; i < logger.GetSinkCount(); ++i) {
		// Note : accès aux sinks nécessite API supplémentaire ou casting
		// Cet exemple suppose un accès direct pour illustration
	}

	if (rotatingSink && rotatingSink->Rotate()) {
		logger.Info("Logs rotated before deployment - old logs archived");
	} else {
		logger.Warn("Failed to rotate logs before deployment");
	}
}
```

## Exemple 3 : Configuration dynamique via fichier de config

```cpp fragment
#include <NKLogger/Sinks/NkRotatingFileSink.h>
#include <NKCore/NkConfig.h>

nkentseu::NkSinkPtr CreateRotatingSinkFromConfig(const nkentseu::NkString& section) {
	using namespace nkentseu;

	// Lecture des paramètres depuis configuration
	NkString filepath = core::Config::GetString(section + ".filepath", "logs/app.log");
	usize maxSize = core::Config::GetUint64(section + ".maxSize", 50 * 1024 * 1024);
	usize maxFiles = core::Config::GetUint64(section + ".maxFiles", 5);
	NkString pattern = core::Config::GetString(section + ".pattern", NkLoggerFormatter::NK_DEFAULT_PATTERN);
	NkLogLevel level = NkLogLevelFromString(core::Config::GetString(section + ".level", "info"));

	// Création et configuration du sink
	auto sink = memory::NkMakeShared<NkRotatingFileSink>(filepath, maxSize, maxFiles);
	sink->SetPattern(pattern);
	sink->SetLevel(level);

	return sink;
}

// Usage au startup :
// auto rotatingSink = CreateRotatingSinkFromConfig("logging.sinks.rotating");
// logger.AddSink(rotatingSink);
```

## Exemple 4 : Monitoring de l'état de rotation

```cpp fragment
#include <NKLogger/Sinks/NkRotatingFileSink.h>

void LogRotationStatus(const nkentseu::NkRotatingFileSink& sink) {
	using namespace nkentseu;

	// Informations de configuration
	NkString filename = sink.GetFilename();
	usize maxSize = sink.GetMaxSize();
	usize maxFiles = sink.GetMaxFiles();
	usize currentSize = sink.GetFileSize();  // Taille réelle sur disque

	// Calculs dérivés
	double usagePercent = (maxSize > 0)
		? (100.0 * currentSize / maxSize)
		: 0.0;
	usize estimatedMaxSpace = maxSize * maxFiles;

	// Logging de statut
	logger.Info("Rotating sink status: file={0}, size={1:.2}MB/{2:.2}MB ({3:.1}%), history={4} files,
  maxSpace={5:.2}GB", filename, currentSize / (1024.0 * 1024.0), maxSize / (1024.0 * 1024.0), usagePercent, maxFiles,
		estimatedMaxSpace / (1024.0 * 1024.0 * 1024.0));
}
```

## Exemple 5 : Testing de la rotation avec génération de logs

```cpp fragment
#include <NKLogger/Sinks/NkRotatingFileSink.h>
#include <NKLogger/NkLogMessage.h>
#include <gtest/gtest.h>

TEST(NkRotatingFileSinkTest, RotationTrigger) {
	const nkentseu::NkString testPath = "test_logs/rotation_test.log";
	constexpr nkentseu::usize TEST_MAX_SIZE = 1024;  // 1 KB pour test rapide
	constexpr nkentseu::usize TEST_MAX_FILES = 3;

	{
		nkentseu::NkRotatingFileSink sink(testPath, TEST_MAX_SIZE, TEST_MAX_FILES);
		ASSERT_TRUE(sink.IsOpen());

		// Générer des logs jusqu'à déclenchement de rotation
		nkentseu::NkLogMessage msg(nkentseu::NkLogLevel::NK_LogLevel_Info, nkentseu::NkString(200, 'X'));
		for (int i = 0; i < 10; ++i) {
			sink.Log(msg);
		}
		sink.Flush();

		// Vérifier que des fichiers de backup ont été créés
		EXPECT_TRUE(NkFileExists(testPath));  // Fichier courant
		// Note : vérification précise des backups dépend du timing exact de rotation
	}

	// Cleanup
	for (usize i = 0; i <= TEST_MAX_FILES; ++i) {
		nkentseu::NkString path = testPath + "." + nkentseu::NkString::Format("%zu", i);
		if (NkFileExists(path)) {
			NkFileDelete(path);
		}
	}
	NkFileDelete(testPath);
}
```

## Exemple 6 : Rotation avec estimation de taille incrémentale (optimisation)

```cpp fragment
#include <NKLogger/Sinks/NkRotatingFileSink.h>

class OptimizedRotatingSink : public nkentseu::NkRotatingFileSink {
public:
	OptimizedRotatingSink(const nkentseu::NkString& path, nkentseu::usize maxSize, nkentseu::usize maxFiles)
		: nkentseu::NkRotatingFileSink(path, maxSize, maxFiles) {
	}

protected:
	// Override pour estimation incrémentale au lieu de stat() à chaque Log()
	void Log(const nkentseu::NkLogMessage& message) override {
		// Écrire le message via la méthode parente
		nkentseu::NkFileSink::Log(message);

		// Estimation incrémentale : ajouter la taille approximative du message
		// Note : approximation car formatage peut varier légèrement
		const nkentseu::usize approxSize = message.message.Length() + 64;  // + metadata
		m_CurrentSize += approxSize;

		// Vérifier la rotation avec l'estimation
		CheckRotation();

		// Recalibrer périodiquement avec la taille réelle (tous les 100 logs)
		static nkentseu::usize logCount = 0;
		if (++logCount >= 100) {
			m_CurrentSize = GetFileSize();  // Recalage via stat()
			logCount = 0;
		}
	}
};
```

NOTES DE MAINTENANCE ET BONNES PRATIQUES
```cpp fragment
1. PERFORMANCE DE GetFileSize() :
   - Utilise stat() : appel système potentiellement coûteux (~1-10 µs)
   - Appelé après chaque Log() : peut impacter le throughput en haute fréquence
   - Optimisation : estimation incrémentale avec recalage périodique (voir Exemple 6)
   - Alternative : buffer de taille avec flush périodique vers stat()

2. ATOMICITÉ DE LA ROTATION :
   - Séquence Close() → rename() → Open() doit être atomic vis-à-vis des autres threads
   - Garantit par m_Mutex hérité de NkFileSink : toutes les méthodes publiques lockent
   - Risk : si crash pendant rotation, fichier .0 peut être partiellement écrit
   - Mitigation : rotation déclenchée uniquement après écriture complète du message

3. GESTION DES ERREURS DE RENAME() :
   - rename() peut échouer (permissions, disque plein, fichier verrouillé)
   - Implémentation actuelle : échec ignoré silencieusement pour robustesse
   - Pour production critique : logger l'erreur et tenter fallback (copie+suppression)

4. SCHÉMA DE NOMMAGE DES BACKUPS :
   - Format : {base}.{index} où 0 = plus récent, maxFiles-1 = plus ancien
   - Avantage : ordre chronologique prévisible, facile à parser pour outils externes
   - Alternative : timestamp dans le nom pour archivage externe (ex: app.log.20240115-143022)

5. ESPACE DISQUE ET NETTOYAGE :
   - Espace maximum utilisé : m_MaxSize * m_MaxFiles (plus fichier courant)
   - Pour gestion proactive : monitorer GetFileSize() et alerte si > seuil
   - Nettoyage externe possible : scripts cron pour archiver/supprimer les .N anciens

6. THREAD-SAFETY HÉRITÉE :
   - Toutes les méthodes publiques acquièrent m_Mutex via NkScopedLock (hérité)
   - CheckRotation() et PerformRotation() appelés depuis Log() qui détient déjà le lock
   - Safe pour partage entre multiples loggers via NkSharedPtr

7. EXTENSIBILITÉ FUTURES :
   - Rotation par temps : override CheckRotation() avec comparaison de timestamps
   - Compression : compresser les backups .N après rotation pour économiser l'espace
   - Upload cloud : envoyer les fichiers .N vers S3/autre après rotation pour archivage distant

8. TESTING :
   - Utiliser de petites valeurs maxSize pour tests unitaires (1 KB au lieu de 50 MB)
   - Tester les cas limites : maxSize = 0, maxFiles = 0, chemin inexistant, permissions refusées
   - Valider le thread-safety avec tests concurrents (TSan, helgrind, etc.)
```
