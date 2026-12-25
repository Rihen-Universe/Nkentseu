<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkDailyFileSink.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/System/NKLogger/src/NKLogger/Sinks/NkDailyFileSink.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

Ce fichier fournit l'implémentation de sink avec rotation automatique quotidienne.
Il combine persistance fichier et gestion d'historique temporel pour production.

## Exemple 1 : Configuration basique avec rotation quotidienne

**Compilés le 25/12/2026 : `../fichier_quotidien.cpp`** (sortie vérifiée par `../fichier_quotidien.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

- `NkConfig.h`/`core::Config`, `NkLogLevelFromString` (le nom réel est `NkStringToLogLevel`), `NkFileExists`/`NkFileDelete`, gtest, `NkLog::Instance().AddSink` sans importer `NkLog.h` n'existent pas ou ne compilent pas : `NkFile`/`NkDirectory::GetFiles` (NKFileSystem), des réglages déjà lus ; le format `{1:02d}` de l'exemple 4 n'existe pas dans le formatage du logger (l'heure est composée à la main) ; `NkString::Format` est de style printf.
- Exemple 2 : le fragment cherchait le sink par une boucle vide ; on garde le pointeur du sink.
- Mesuré : `Rotate()` renomme le fichier courant en `nom.AAAAMMJJ` (date du jour) et en rouvre un neuf. Un SECOND `Rotate()` le même jour rend `true` mais ne crée pas de seconde sauvegarde (le renommage vers un nom existant échoue en silence sous Windows et son résultat est ignoré) : la sortie de l'exemple compte les sauvegardes (0, 1, 1) sans citer leur nom, qui change chaque jour.
- La rotation automatique à l'heure fixée n'est pas testable sans changer l'horloge (la page le dit) : l'exemple la remplace par `Rotate()`. `SetRotationTime` et `SetMaxDays` (0 = illimité) existent et ne sont pas cités par la page.

```cpp fragment
#include <NKLogger/Sinks/NkDailyFileSink.h>

void SetupDailyRotatingLogging() {
	// Rotation quotidienne à minuit, conservation de 7 jours
	auto dailySink = nkentseu::memory::NkMakeShared<nkentseu::NkDailyFileSink>(
		"logs/app.log",              // Chemin de base
		0,                           // Heure de rotation: 00:00 (minuit)
		0,                           // Minute de rotation
		7                            // Conserver 7 jours de backups
	);

	// Configuration optionnelle
	dailySink->SetLevel(nkentseu::NkLogLevel::NK_LogLevel_Info);
	dailySink->SetPattern("[%Y-%m-%d %H:%M:%S] [%L] %v");

	// Ajout au logger global
	nkentseu::NkLog::Instance().AddSink(dailySink);

	// Logging normal : rotation automatique quand la date change à minuit
	logger.Info("Application started with daily rotating file logging");
}
```

## Exemple 2 : Rotation manuelle avant opération critique

```cpp fragment
#include <NKLogger/Sinks/NkDailyFileSink.h>

void PreDeploymentLogRotation() {
	auto& logger = nkentseu::NkLog::Instance();

	// Recherche du sink quotidien parmi les sinks configurés
	nkentseu::NkDailyFileSink* dailySink = nullptr;
	for (usize i = 0; i < logger.GetSinkCount(); ++i) {
		// Note : accès aux sinks nécessite API supplémentaire ou casting
		// Cet exemple suppose un accès direct pour illustration
	}

	if (dailySink && dailySink->Rotate()) {
		logger.Info("Logs rotated before deployment - old logs archived with date suffix");
	} else {
		logger.Warn("Failed to rotate logs before deployment");
	}
}
```

## Exemple 3 : Configuration dynamique via fichier de config

```cpp fragment
#include <NKLogger/Sinks/NkDailyFileSink.h>
#include <NKCore/NkConfig.h>

nkentseu::NkSinkPtr CreateDailySinkFromConfig(const nkentseu::NkString& section) {
	using namespace nkentseu;

	// Lecture des paramètres depuis configuration
	NkString filepath = core::Config::GetString(section + ".filepath", "logs/app.log");
	int rotationHour = static_cast<int>(core::Config::GetInt64(section + ".rotationHour", 0));
	int rotationMinute = static_cast<int>(core::Config::GetInt64(section + ".rotationMinute", 0));
	usize maxDays = core::Config::GetUint64(section + ".maxDays", 7);
	NkString pattern = core::Config::GetString(section + ".pattern", NkLoggerFormatter::NK_DEFAULT_PATTERN);
	NkLogLevel level = NkLogLevelFromString(core::Config::GetString(section + ".level", "info"));

	// Validation des paramètres de rotation
	if (rotationHour < 0 || rotationHour > 23) rotationHour = 0;
	if (rotationMinute < 0 || rotationMinute > 59) rotationMinute = 0;

	// Création et configuration du sink
	auto sink = memory::NkMakeShared<NkDailyFileSink>(filepath, rotationHour, rotationMinute, maxDays);
	sink->SetPattern(pattern);
	sink->SetLevel(level);

	return sink;
}

// Usage au startup :
// auto dailySink = CreateDailySinkFromConfig("logging.sinks.daily");
// logger.AddSink(dailySink);
```

## Exemple 4 : Monitoring de l'état de rotation

```cpp fragment
#include <NKLogger/Sinks/NkDailyFileSink.h>

void LogDailyRotationStatus(const nkentseu::NkDailyFileSink& sink) {
	using namespace nkentseu;

	// Informations de configuration
	NkString filename = sink.GetFilename();
	int rotHour = sink.GetRotationHour();
	int rotMinute = sink.GetRotationMinute();
	usize maxDays = sink.GetMaxDays();

	// Logging de statut
	logger.Info("Daily rotating sink status: file={0}, rotation={1:02d}:{2:02d}, maxDays={3}",
		filename,
		rotHour,
		rotMinute,
		maxDays == 0 ? "unlimited" : NkString::Format("%zu", maxDays));
}
```

## Exemple 5 : Testing de la rotation avec manipulation de date

```cpp fragment
#include <NKLogger/Sinks/NkDailyFileSink.h>
#include <NKLogger/NkLogMessage.h>
#include <gtest/gtest.h>

TEST(NkDailyFileSinkTest, RotationTrigger) {
	const nkentseu::NkString testPath = "test_logs/daily_rotation_test.log";

	{
		// Rotation à 00:00, conservation de 3 jours pour test
		nkentseu::NkDailyFileSink sink(testPath, 0, 0, 3);
		ASSERT_TRUE(sink.IsOpen()) << "Failed to open test log file";

		// Message de test
		nkentseu::NkLogMessage msg(nkentseu::NkLogLevel::NK_LogLevel_Info, "Test daily entry");
		sink.Log(msg);
		sink.Flush();

		// Vérification que le fichier courant existe
		EXPECT_TRUE(NkFileExists(testPath));

		// Note : tester la rotation automatique nécessite de manipuler l'heure système
		// ou d'appeler Rotate() manuellement pour validation
	}

	// Cleanup
	NkFileDelete(testPath);
	// Supprimer aussi les backups potentiels : testPath.YYYYMMDD
}
```

## Exemple 6 : Rotation avec heure personnalisée pour fenêtre de maintenance

```cpp fragment
#include <NKLogger/Sinks/NkDailyFileSink.h>

void SetupMaintenanceWindowRotation() {
	using namespace nkentseu;

	// Rotation à 4h du matin pendant la fenêtre de maintenance
	auto dailySink = memory::NkMakeShared<NkDailyFileSink>(
		"logs/app.log",
		4,   // Heure: 04:00
		0,   // Minute: 00
		14   // Conserver 2 semaines de backups
	);

	// Configuration pour lisibilité
	dailySink->SetPattern("[%Y-%m-%d %H:%M:%S] [%L] [%n] %v");

	logger.Info("Daily rotation configured at 04:00 with 14-day retention");
}
```

NOTES DE MAINTENANCE ET BONNES PRATIQUES
```cpp fragment
1. PERFORMANCE DE CheckRotation() :
   - Vérification limitée à une fois par minute via m_LastCheck
   - localtime() appelé uniquement si minute écoulée depuis dernière vérification
   - Comparaison de date : simple comparaison d'entiers (tm_year, tm_mon, tm_mday)
   - Overhead négligeable en régime normal : < 1 µs par appel Log()

2. ATOMICITÉ DE PerformRotation() :
   - Séquence Close() → rename() → Open() doit être exécutée atomiquement
   - Garantit par le fait que cette méthode est appelée uniquement depuis
	 Log() ou Rotate() qui acquièrent déjà m_Mutex
   - Risk : crash pendant rotation → fichier backup potentiellement partiel
   - Mitigation : rotation déclenchée uniquement après écriture complète du message

3. GESTION DES ERREURS DE rename() :
   - rename() peut échouer : permissions, disque plein, fichier verrouillé
   - Implémentation : (void)::rename() ignore le code de retour
   - Pour production critique : logger l'erreur et tenter fallback (copie+suppression)
   - Alternative : retourner bool pour propagation d'erreur contrôlée

4. FORMAT DE NOMMAGE DES BACKUPS :
   - Format fixe : {base_filename}.YYYYMMDD (ex: app.log.20240115)
   - Avantage : tri chronologique naturel, facile à parser pour outils externes
   - Alternative : timestamp dans le nom pour précision sub-jour (ex: app.log.20240115-043022)

5. NETTOYAGE DES ANCIENS FICHIERS :
   - CleanOldFiles() appelé après chaque rotation si m_MaxDays > 0
   - Parcours du répertoire : O(n) avec n = nombre de fichiers dans le dossier
   - Pour grands répertoires : envisager cache ou index pour optimisation
   - Suppression via remove() : échecs ignorés silencieusement pour robustesse

6. THREAD-SAFETY HÉRITÉE :
   - Toutes les méthodes publiques acquièrent m_Mutex via NkScopedLock (hérité)
   - CheckRotation() et PerformRotation() appelés depuis Log() avec lock déjà acquis
   - Safe pour partage entre multiples loggers via NkSharedPtr

7. COMPATIBILITÉ MULTIPLATEFORME :
   - rename()/remove() : standards C, portables Windows/POSIX
   - localtime_r/localtime_s : abstraction via #ifdef pour thread-safety
   - Directory listing : FindFirstFile (Windows) vs opendir/readdir (POSIX)
   - Chemins : NkString gère / et \, NkEnsureParentDirectory() dans NkFileSink

8. EXTENSIBILITÉ FUTURES :
   - Rotation par semaine/mois : étendre CheckRotation() avec logique calendrier
   - Compression : compresser les backups après rotation pour économiser l'espace
   - Upload cloud : envoyer les backups vers S3/autre après rotation pour archivage distant
   - Hook personnalisé : callback avant/après rotation pour intégration monitoring

9. TESTING :
   - Utiliser de petites valeurs maxDays pour tests unitaires (1-3 jours)
   - Tester les cas limites : maxDays = 0, heure de rotation invalide, chemin inexistant
   - Valider le thread-safety avec tests concurrents (TSan, helgrind, etc.)
   - Pour tester la rotation automatique : mock de localtime() ou manipulation d'horloge
```
