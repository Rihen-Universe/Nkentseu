<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkFileSink.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/System/NKLogger/src/NKLogger/Sinks/NkFileSink.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

Ce fichier fournit l'implémentation de sink pour persistance fichier.
Il combine thread-safety, gestion d'erreurs robuste et extensibilité.

## Exemple 1 : Configuration basique d'un sink fichier

**Compilés le 25/12/2026 : `../fichier_journal.cpp`** (sortie vérifiée par `../fichier_journal.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

- `NkString::Format` est de style printf (`"%d"`), pas à accolades : le `Format("{0}.{1}", ...)` du fragment produit un nom faux ; `NkFileRename`, `NkFileExists`, `NkFileDelete`, `NkReadFileContents`, `NkDateTime`, `GetFileSink`, `core::Config`, gtest n'existent pas : `NkFile::Move/Exists/Delete/ReadAllText` (NKFileSystem), un numéro de jour, des réglages déjà lus.
- `m_Filename` est PRIVÉ : le fragment l'utilisait dans une classe dérivée (exemples 2 et 3) ; seuls `GetFilenameUnlocked()`, `OpenUnlocked()` et `CloseUnlocked()` sont protégés. Le nom d'un sink existant ne peut pas changer : la rotation quotidienne remplace le sink.
- DÉFAUT DE DOCUMENTATION ET PIÈGE : appeler `GetFileSize()` dans `CheckRotation()` (exemple 2) bloque, car `Log()` tient déjà le mutex du sink que `GetFileSize()` reprend (mutex non récursif) ; l'exemple interroge `NkFile::GetFileSize` avec `GetFilenameUnlocked()`.
- Mesuré : avec le constructeur `NkFileSink(chemin, true)` (troncature), `Open()` après `Close()` VIDE de nouveau le fichier (les lignes écrites avant la maintenance disparaissent) ; l'exemple 4 utilise donc le constructeur en ajout. Le niveau du sink (`SetLevel`) filtre bien, mais c'est le motif du logger qui s'applique (voir la page NkConsoleSink).

```cpp fragment
#include <NKLogger/Sinks/NkFileSink.h>

void SetupFileLogging() {
	// Création avec append mode (défaut)
	auto fileSink = nkentseu::memory::NkMakeShared<nkentseu::NkFileSink>("logs/app.log");

	// Configuration optionnelle
	fileSink->SetLevel(nkentseu::NkLogLevel::NK_LogLevel_Info);  // Filtrage par niveau
	fileSink->SetPattern("[%Y-%m-%d %H:%M:%S] [%L] %v");  // Pattern lisible

	// Ajout au logger global
	nkentseu::NkLog::Instance().AddSink(fileSink);

	// Vérification d'état
	if (fileSink->IsOpen()) {
		logger.Info("File logging enabled: {0}", fileSink->GetFilename());
	}
}
```

## Exemple 2 : Rotation de fichier par taille via héritage

```cpp fragment
#include <NKLogger/Sinks/NkFileSink.h>

class SizeRotatingFileSink : public nkentseu::NkFileSink {
public:
	SizeRotatingFileSink(const nkentseu::NkString& path, nkentseu::usize maxSizeBytes)
		: nkentseu::NkFileSink(path)
		, m_MaxSize(maxSizeBytes) {
	}

protected:
	void CheckRotation() override {
		// Vérification thread-safe via méthode protégée
		if (GetFileSize() >= m_MaxSize) {
			RotateFile();
		}
	}

private:
	nkentseu::usize m_MaxSize;

	void RotateFile() {
		// Fermeture avant manipulation du fichier
		CloseUnlocked();

		// Rotation : app.log → app.log.1, app.log.1 → app.log.2, etc.
		RotateBackups();

		// Réouverture du nouveau fichier vide
		OpenUnlocked();
	}

	void RotateBackups() {
		// Décaler les backups existants
		for (int i = 9; i >= 1; --i) {
			nkentseu::NkString oldPath = nkentseu::NkString::Format("{0}.{1}", m_Filename.CStr(), i);
			nkentseu::NkString newPath = nkentseu::NkString::Format("{0}.{1}", m_Filename.CStr(), i + 1);

			if (nkentseu::NkFileExists(oldPath)) {
				if (i == 9) {
					nkentseu::NkFileDelete(oldPath);  // Supprimer le plus ancien
				} else {
					nkentseu::NkFileRename(oldPath, newPath);
				}
			}
		}

		// Renommer le courant en .1
	 if (nkentseu::NkFileExists(m_Filename)) {
			nkentseu::NkString backup = nkentseu::NkString::Format("{0}.1", m_Filename.CStr());
			nkentseu::NkFileRename(m_Filename, backup);
		}
	}
};

// Usage :
// auto rotatingSink = nkentseu::memory::NkMakeShared<SizeRotatingFileSink>(
//     "logs/app.log",
//     50 * 1024 * 1024  // 50 MB max
// );
// logger.AddSink(rotatingSink);
```

## Exemple 3 : Rotation quotidienne par date dans le nom de fichier

```cpp fragment
#include <NKLogger/Sinks/NkFileSink.h>
#include <NKCore/NkDateTime.h>  // Hypothétique

class DailyRotatingFileSink : public nkentseu::NkFileSink {
public:
	DailyRotatingFileSink(const nkentseu::NkString& basePath)
		: nkentseu::NkFileSink(MakeDailyFilename(basePath))
		, m_BasePath(basePath) {
	}

protected:
	void CheckRotation() override {
		nkentseu::NkString expectedFile = MakeDailyFilename(m_BasePath);
		if (GetFilenameUnlocked() != expectedFile) {
			// Nouveau jour : changer de fichier
			CloseUnlocked();
			SetFilenameUnlocked(expectedFile);
			OpenUnlocked();
		}
	}

private:
	nkentseu::NkString m_BasePath;

	static nkentseu::NkString MakeDailyFilename(const nkentseu::NkString& basePath) {
		nkentseu::NkString date = nkentseu::NkDateTime::Now().ToString("%Y-%m-%d");
		return nkentseu::NkString::Format("{0}-{1}.log", basePath.CStr(), date.CStr());
	}

	void SetFilenameUnlocked(const nkentseu::NkString& filename) {
		// Helper pour modifier m_Filename sans lock (prérequis : lock détenu)
		const_cast<NkString&>(m_Filename) = filename;
	}
};
```

## Exemple 4 : Gestion manuelle d'ouverture/fermeture pour maintenance

```cpp fragment
#include <NKLogger/Sinks/NkFileSink.h>

void MaintenanceWindow() {
	auto& logger = nkentseu::NkLog::Instance();
	auto* fileSink = dynamic_cast<nkentseu::NkFileSink*>(GetFileSink(logger));

	if (fileSink && fileSink->IsOpen()) {
		// Pause temporaire du logging fichier pour maintenance
		fileSink->Close();

		// Opérations de maintenance sur le fichier de log
		CompressLogFile(fileSink->GetFilename());
		ArchiveOldLogs();

		// Reprise du logging
		if (fileSink->Open()) {
			logger.Info("Logging resumed after maintenance");
		} else {
			logger.Error("Failed to reopen log file after maintenance");
		}
	}
}
```

## Exemple 5 : Configuration dynamique via fichier de config

```cpp fragment
#include <NKLogger/Sinks/NkFileSink.h>
#include <NKCore/NkConfig.h>

nkentseu::NkSinkPtr CreateFileSinkFromConfig(const nkentseu::NkString& section) {
	using namespace nkentseu;

	// Lecture des paramètres depuis configuration
	NkString filepath = core::Config::GetString(section + ".filepath", "logs/app.log");
	bool truncate = core::Config::GetBool(section + ".truncate", false);
	NkString pattern = core::Config::GetString(section + ".pattern", NkLoggerFormatter::NK_DEFAULT_PATTERN);
	NkLogLevel level = NkLogLevelFromString(core::Config::GetString(section + ".level", "info"));

	// Création et configuration du sink
	auto sink = memory::NkMakeShared<NkFileSink>(filepath, truncate);
	sink->SetPattern(pattern);
	sink->SetLevel(level);

	return sink;
}

// Usage au startup :
// auto fileSink = CreateFileSinkFromConfig("logging.sinks.file");
// logger.AddSink(fileSink);
```

## Exemple 6 : Testing avec vérification d'écriture

```cpp fragment
#include <NKLogger/Sinks/NkFileSink.h>
#include <NKLogger/NkLogMessage.h>
#include <gtest/gtest.h>

TEST(NkFileSinkTest, BasicWrite) {
	const nkentseu::NkString testPath = "test_logs/basic_write.log";

	{
		nkentseu::NkFileSink sink(testPath, true);  // truncate pour test propre
		ASSERT_TRUE(sink.IsOpen()) << "Failed to open test log file";

		// Message de test
		nkentseu::NkLogMessage msg(
			nkentseu::NkLogLevel::NK_LogLevel_Info,
			"Test message",
			"test.cpp", 42, "TestFunction"
		);
		sink.Log(msg);
		sink.Flush();  // Force écriture disque
	}

	// Vérification : le fichier existe et contient le message
	EXPECT_TRUE(NkFileExists(testPath));
	nkentseu::NkString content = NkReadFileContents(testPath);
	EXPECT_TRUE(content.Contains("Test message"));

	// Cleanup
	NkFileDelete(testPath);
}
```

NOTES DE MAINTENANCE ET BONNES PRATIQUES
```cpp fragment
1. GESTION DES ERREURS D'ÉCRITURE :
   - fwrite/fputc échecs sont ignorés silencieusement pour robustesse
   - Pour debugging : vérifier errno après échec d'ouverture/écriture
   - En production : monitorer IsOpen() et GetFileSize() pour détection proactive

2. BUFFERING ET PERFORMANCE :
   - Buffering désactivé par défaut (_IONBF) pour persistance immédiate
   - Pour performance : envisager _IOFBF avec Flush() périodique via timer
   - Trade-off : persistance vs throughput → choisir selon cas d'usage

3. ROTATION DE FICHIER :
   - CheckRotation() appelé après chaque Log() : garder l'implémentation légère
   - Pour rotation complexe : déléguer à un thread dédié ou timer externe
   - Toujours Close() avant manipulation du fichier, puis Open() pour reprise

4. CHEMINS DE FICHIERS MULTIPLATEFORME :
   - Utiliser NKCore/NkPath pour normalisation des chemins (/ vs \)
   - NkEnsureParentDirectory() gère déjà les deux séparateurs
   - Pour chemins relatifs : basés sur le working directory du processus

5. THREAD-SAFETY :
   - Toutes les méthodes publiques acquièrent m_Mutex via NkScopedLock
   - Les méthodes Unlocked() sont pour usage interne uniquement avec lock déjà détenu
   - Les sinks partagés entre loggers : safe car mutex interne à chaque sink

6. EXTENSIBILITÉ FUTURES :
   - Pour compression : override Log() pour écriture dans buffer compressé
   - Pour chiffrement : wrapper du FILE* avec couche de chiffrement
   - Pour réseau : dériver vers NkNetworkSink avec envoi TCP/UDP au lieu de fichier

7. TESTING :
   - Utiliser des chemins temporaires uniques pour éviter les collisions
   - Toujours cleanup les fichiers de test dans les destructeurs de test
   - Tester les cas limites : chemin inexistant, permissions refusées, disque plein
```
