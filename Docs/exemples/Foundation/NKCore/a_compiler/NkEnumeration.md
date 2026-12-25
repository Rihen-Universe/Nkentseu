<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkEnumeration.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/Foundation/NKCore/src/NKCore/NkEnumeration.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

Ce fichier fournit des utilitaires pour la manipulation type-safe d'énumérations.

## Exemple 1 : Wrapper simple avec ToString() manuel

**Compilés le 25/12/2026 : `../enumeration.cpp`** (sortie vérifiée par `../enumeration.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

`NkEnumeration.h` ne contient plus aucun en-tête de la bibliothèque standard : `std::string` est remplacé par `NkEnumText` (tampon fixe de 127 caractères, sans allocation ; NkString ne peut pas servir ici car NKContainers dépend de NKCore), `ToString()` rend un `NkEnumText` (s'affiche avec `.CStr()` et `NkPrintln`), l'opérateur `<<` sur `std::ostream` est retiré, `FromString` reçoit un `const char *`. Aucun autre code du dépôt n'utilisait cet en-tête.
Corrections du code trouvées en compilant : la macro `NkEnumeration()` ne pouvait jamais compiler (`NKENTSEU_API`, défini nulle part, sur l'enum class et sur la classe ; `override` sans classe de base dans `NK_ENUM_TO_STRING_BEGIN`).
Fragments des pages remplacés : `std::cout`, `std::string`, `std::unordered_map`, `std::ifstream` (lecture de fichier hors sujet). `NK_ENUM_TO_STRING_ADD_CONTENT(Permission::Read)` écrirait « Permission::Read » : utilise `ADD_CONTENT2(Read)` avec `using Enum = ...;` dans la classe. Les opérateurs bitwise de la base sont en commentaire : le wrapper active `|=`. `Permission::Read | Permission::Write` n'existe pas sur une enum class. La macro `NkEnumeration(LogLevel, ...)` crée `EnumLogLevel` (l'enum class) et `LogLevel` (le wrapper) : écris `EnumLogLevel::Warning` ; le wrapper n'a pas d'opérateur d'ordre (`>=`), compare par `==`. Les noms de plusieurs drapeaux sont mis bout à bout, sans séparateur. L'exemple 5 (journal du cadre) n'est pas repris : NkFoundationLog est dans NKPlatform.

```cpp fragment
#include "NKCore/NkEnumeration.h"
#include <iostream>

// Définition d'une enum de status
enum class ConnectionState : uint8_t {
	Disconnected = 0,
	Connecting = 1,
	Connected = 2,
	Error = 3
};

// Wrapper avec ToString() personnalisé
class ConnectionStateEnum : public nkentseu::NkEnumeration<ConnectionState, uint8_t> {
public:
	using NkEnumeration::NkEnumeration;  // Hériter des constructeurs

	std::string ToString() const override {
		switch (static_cast<ConnectionState>(value)) {
			case ConnectionState::Disconnected: return "Disconnected";
			case ConnectionState::Connecting:   return "Connecting";
			case ConnectionState::Connected:    return "Connected";
			case ConnectionState::Error:        return "Error";
			default: return "Unknown(" + std::to_string(value) + ")";
		}
	}
};

// Usage
void PrintConnectionState() {
	ConnectionStateEnum state(ConnectionState::Connected);
	std::cout << "State: " << state.ToString() << std::endl;  // "State: Connected"

	// Conversion implicite vers type sous-jacent
	uint8_t raw = state;  // raw == 2

	// Comparaison avec valeur enum
	if (state == ConnectionState::Connected) {
		std::cout << "Connection established!" << std::endl;
	}
}
```

## Exemple 2 : Enum de type flags avec opérations bitwise

```cpp fragment
#include "NKCore/NkEnumeration.h"
#include <iostream>

// Définition d'une enum pour permissions (bitmask)
enum class Permission : uint8_t {
	None  = 0,
	Read  = 1 << 0,  // 0x01
	Write = 1 << 1,  // 0x02
	Exec  = 1 << 2,  // 0x04
	All   = Read | Write | Exec  // 0x07
};

// Wrapper avec opérateurs bitwise activés et ToString() pour flags
class PermissionEnum : public nkentseu::NkEnumeration<Permission, uint8_t> {
public:
	using NkEnumeration::NkEnumeration;

	// Activer les opérateurs bitwise (décommentés depuis la base)
	PermissionEnum operator|(Permission p) const noexcept {
		return PermissionEnum(value | static_cast<BASE_TYPE>(p));
	}
	PermissionEnum& operator|=(Permission p) noexcept {
		value |= static_cast<BASE_TYPE>(p);
		return *this;
	}

	// ToString() qui liste tous les flags actifs
	std::string ToString() const override {
		NK_ENUM_TO_STRING_BEGIN
		NK_ENUM_TO_STRING_ADD_CONTENT(Permission::Read)
		NK_ENUM_TO_STRING_ADD_CONTENT(Permission::Write)
		NK_ENUM_TO_STRING_ADD_CONTENT(Permission::Exec)
		if (value == 0) { return "None"; }
		NK_ENUM_TO_STRING_END(Unknown)
	}
};

// Usage
void ManagePermissions() {
	// Création de combinaisons de flags
	PermissionEnum userPerms = Permission::Read | Permission::Write;

	// Test de présence de flag
	if (userPerms.HasFlag(Permission::Read)) {
		std::cout << "User can read" << std::endl;
	}

	// Ajout dynamique d'un flag
	userPerms |= Permission::Exec;
	std::cout << "Permissions: " << userPerms.ToString() << std::endl;
	// Output: "Permissions: ReadWriteExec" (ou concaténé selon l'ordre)

	// Comparaison avec valeur combinée
	if (userPerms == Permission::All) {
		std::cout << "User has all permissions" << std::endl;
	}
}
```

## Exemple 3 : Utilisation de la macro NkEnumeration() pour définition concise

```cpp fragment
#include "NKCore/NkEnumeration.h"
#include <iostream>

// Définition ultra-concise d'une enum avec ToString() généré
NkEnumeration(
	LogLevel,              // Nom de la classe wrapper
	uint8_t,               // Type de base pour stockage
	NK_ENUM_TO_STRING_BEGIN
		NK_ENUM_TO_STRING_SET_CONTENT2(Debug)
		NK_ENUM_TO_STRING_SET_CONTENT2(Info)
		NK_ENUM_TO_STRING_SET_CONTENT2(Warning)
		NK_ENUM_TO_STRING_SET_CONTENT2(Error)
		NK_ENUM_TO_STRING_SET_CONTENT2(Critical)
	NK_ENUM_TO_STRING_END(Unknown),  // Fallback si valeur hors-range
	,                    // Pas de méthodes supplémentaires
	// Valeurs de l'enum class
	Debug = 0,
	Info = 1,
	Warning = 2,
	Error = 3,
	Critical = 4
);

// Usage
void LogMessage(LogLevel level, const std::string& msg) {
	// ToString() généré automatiquement
	std::cout << "[" << level.ToString() << "] " << msg << std::endl;

	// Comparaison type-safe
	if (level >= LogLevel::Warning) {
		// Traiter les warnings et erreurs de manière prioritaire
		SendAlert(msg);
	}
}

// Exemple d'appel
void AppStartup() {
	LogMessage(LogLevel::Info, "Application started");
	LogMessage(LogLevel::Debug, "Loading configuration...");
	// Output:
	// [Info] Application started
	// [Debug] Loading configuration...
}
```

## Exemple 4 : Sérialisation/Deserialization via string (config files)

```cpp fragment
#include "NKCore/NkEnumeration.h"
#include <fstream>
#include <unordered_map>

// Enum pour modes de rendu graphique
enum class RenderMode : uint8_t {
	Software = 0,
	OpenGL = 1,
	Vulkan = 2,
	DirectX12 = 3,
	Metal = 4
};

class RenderModeEnum : public nkentseu::NkEnumeration<RenderMode, uint8_t> {
public:
	using NkEnumeration::NkEnumeration;

	std::string ToString() const override {
		NK_ENUM_TO_STRING_BEGIN
		NK_ENUM_TO_STRING_SET_CONTENT2(Software)
		NK_ENUM_TO_STRING_SET_CONTENT2(OpenGL)
		NK_ENUM_TO_STRING_SET_CONTENT2(Vulkan)
		NK_ENUM_TO_STRING_SET_CONTENT2(DirectX12)
		NK_ENUM_TO_STRING_SET_CONTENT2(Metal)
		NK_ENUM_TO_STRING_END(Unknown)
	}

	// Parser manuel plus robuste que les macros expérimentales
	static RenderModeEnum FromString(const std::string& str) {
		static const std::unordered_map<std::string, RenderMode> lookup = {
			{"Software", RenderMode::Software},
			{"OpenGL", RenderMode::OpenGL},
			{"Vulkan", RenderMode::Vulkan},
			{"DirectX12", RenderMode::DirectX12},
			{"Metal", RenderMode::Metal}
		};

		auto it = lookup.find(str);
		if (it != lookup.end()) {
			return RenderModeEnum(it->second);
		}
		return RenderModeEnum(RenderMode::Software);  // Fallback
	}
};

// Chargement de configuration depuis fichier
RenderModeEnum LoadGraphicsConfig(const std::string& configFile) {
	std::ifstream file(configFile);
	std::string line;

	while (std::getline(file, line)) {
		if (line.find("render_mode=") == 0) {
			std::string value = line.substr(12);  // Extraire après "render_mode="
			return RenderModeEnum::FromString(value);
		}
	}
	return RenderModeEnum(RenderMode::OpenGL);  // Default si non spécifié
}

// Sauvegarde de configuration
void SaveGraphicsConfig(const std::string& configFile, RenderModeEnum mode) {
	std::ofstream file(configFile);
	file << "render_mode=" << mode.ToString() << std::endl;
	// Output dans le fichier: "render_mode=Vulkan"
}
```

## Exemple 5 : Intégration avec système de logging du framework

```cpp fragment
#include "NKCore/NkEnumeration.h"
#include "NKCore/NkFoundationLog.h"  // Système de logging NKCore

// Niveaux de sévérité pour logs
NkEnumeration(
	LogSeverity,
	uint8_t,
	NK_ENUM_TO_STRING_BEGIN
		NK_ENUM_TO_STRING_SET_CONTENT2(Trace)
		NK_ENUM_TO_STRING_SET_CONTENT2(Debug)
		NK_ENUM_TO_STRING_SET_CONTENT2(Info)
		NK_ENUM_TO_STRING_SET_CONTENT2(Warning)
		NK_ENUM_TO_STRING_SET_CONTENT2(Error)
		NK_ENUM_TO_STRING_SET_CONTENT2(Critical)
	NK_ENUM_TO_STRING_END(Unknown),
	// Méthode utilitaire pour vérifier si un niveau doit être loggé
	bool ShouldLog(LogSeverity minLevel) const {
		return static_cast<BASE_TYPE>(value) >= static_cast<BASE_TYPE>(minLevel.value);
	},
	Trace = 0, Debug = 1, Info = 2, Warning = 3, Error = 4, Critical = 5
);

// Logger contextuel avec filtrage par sévérité
class ContextLogger {
public:
	ContextLogger(LogSeverity minLevel) : m_minLevel(minLevel) {}

	template <typename... Args>
	void Log(LogSeverity level, const char* format, Args&&... args) {
		// Filtrage : ne logger que si niveau >= seuil configuré
		if (level.ShouldLog(m_minLevel)) {
			NK_FOUNDATION_LOG(level.ToString().c_str(), format, std::forward<Args>(args)...);
		}
	}

	// Raccourcis pour niveaux courants
	template <typename... Args>
	void Info(const char* format, Args&&... args) {
		Log(LogSeverity::Info, format, std::forward<Args>(args)...);
	}

	template <typename... Args>
	void Error(const char* format, Args&&... args) {
		Log(LogSeverity::Error, format, std::forward<Args>(args)...);
	}

private:
	LogSeverity m_minLevel;  // Seuil de filtrage
};

// Usage
void ApplicationLoop() {
	ContextLogger logger(LogSeverity::Warning);  // Ne logger que warnings+

	logger.Info("This won't appear");      // Filtré (Info < Warning)
	logger.Warning("Low memory warning");  // Affiché
	logger.Error("Critical failure!");     // Affiché
}
```
