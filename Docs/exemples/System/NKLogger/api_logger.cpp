/**
 * @file api_logger.cpp
 * @brief Exemple de la documentation (NKLogger) : NkLoggerApi, d'après les fragments de NkLoggerApi.h
 *        (a_compiler/NkLoggerApi.md) rendus compilables : fonctions C exportées, classe exportée, structures alignées,
 *        modes de construction, fonctions en ligne et appel rapide, dépréciation, intégration avec les autres modules.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à api_logger.attendu.
 *          L'exemple est construit en mode statique (NKENTSEU_LOGGER_STATIC_LIB) : NKENTSEU_LOGGER_API est alors vide.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKLogger/NkLoggerApi.h"
#include "NKLogger/NkLogger.h"
#include "NKLogger/Sinks/NkConsoleSink.h"
#include "NKPlatform/NkPlatformExport.h"
#include "NKPlatform/NkArchDetect.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

// Un petit journal partagé par les fonctions de l'exemple.
// (Un NkLogger a des fonctions virtuelles et un destructeur non virtuel : on évite delete sur un pointeur, voir la note.)
static NkLogger gJournal("ApiC");

// [extrait:fonctions_c]
// Exemple 1 : des fonctions C publiques à visibilité contrôlée. Le fragment s'appuyait sur
// NKENTSEU_LOGGER_EXTERN_C_BEGIN/END, qui n'existent pas : la macro de NKPlatform est NKENTSEU_EXTERN_C_BEGIN/END.
// LoggerImpl (NKLogger/Internal/LoggerImpl.h) n'existe pas non plus : les fonctions utilisent un NkLogger.
NKENTSEU_EXTERN_C_BEGIN

NKENTSEU_LOGGER_API void Logger_Initialize(const char *nom);
NKENTSEU_LOGGER_API void Logger_Shutdown(void);
NKENTSEU_LOGGER_API void Logger_LogInfo(const char *message);
NKENTSEU_LOGGER_API void Logger_LogError(const char *message);
NKENTSEU_LOGGER_API int Logger_GetLogLevel(void);
NKENTSEU_LOGGER_API void Logger_SetLogLevel(int niveau);

NKENTSEU_EXTERN_C_END

void Logger_Initialize(const char *nom) {
	(void)nom; // le nom du logger est fixé à la construction : SetName est protégée
	auto console = memory::NkMakeShared<NkConsoleSink>();
	console->SetColorEnabled(false);
	console->SetUseStderrForErrors(false);
	gJournal.AddSink(console);
	gJournal.SetPattern("[%L] %n : %v");
}
void Logger_Shutdown(void) {
	gJournal.ClearSinks();
}
void Logger_LogInfo(const char *message) {
	gJournal.Info("{0}", message);
}
void Logger_LogError(const char *message) {
	gJournal.Error("{0}", message);
}
int Logger_GetLogLevel(void) {
	return static_cast<int>(gJournal.GetLevel());
}
void Logger_SetLogLevel(int niveau) {
	gJournal.SetLevel(static_cast<NkLogLevel>(niveau));
}
// [/extrait]

// [extrait:classe]
// Exemple 2 : une classe exportée. Les membres privés n'ont pas besoin d'export ; NKENTSEU_LOGGER_API_FORCE_INLINE
// pour une petite fonction, NKENTSEU_LOGGER_FAST_CALL pour un chemin chaud. Le fragment mêlait std::string et
// std::unique_ptr<void> (qui ne compile pas) : un NkString suffit.
class NKENTSEU_LOGGER_CLASS_EXPORT GestionnaireDeJournal {
	public:
		NKENTSEU_LOGGER_API GestionnaireDeJournal() : mNom("Gestionnaire"), mNiveau(2), mInitialise(false) {}
		NKENTSEU_LOGGER_API bool Initialiser(const char *nom) {
			mNom = nom;
			mInitialise = true;
			return true;
		}
		NKENTSEU_LOGGER_API bool EstInitialise() const { return mInitialise; }
		NKENTSEU_LOGGER_API_FORCE_INLINE const char *Nom() const { return mNom.CStr(); }
		NKENTSEU_LOGGER_FAST_CALL void JournalRapide(const char *message) { ++mMessages; (void)message; }
		NKENTSEU_LOGGER_API int Niveau() const { return mNiveau; }
		NKENTSEU_LOGGER_API void FixerNiveau(int niveau) { mNiveau = niveau; }
		NKENTSEU_LOGGER_API nk_int32 Messages() const { return mMessages; }

	private:
		NkString mNom;
		int mNiveau;
		bool mInitialise;
		nk_int32 mMessages = 0;
};
// [/extrait]

// [extrait:alignement]
// Exemple 3 : des structures alignées. NKENTSEU_ALIGN_64 placé sur la STRUCTURE n'aligne que la structure, pas ses
// champs ; les champs gardent leurs décalages naturels (mesuré). Le commentaire « padding automatique » du fragment est
// vrai pour la taille totale (multiple de 64), pas pour les champs.
struct NKENTSEU_ALIGN_64 EntreeDeLot {
	nk_uint64 horodatage;
	nk_uint32 fil;
	nk_uint32 niveau;
	nk_uint64 contexte;
	char message[240];
};
// [/extrait]

// [extrait:rapide]
// Exemple 8 : un appel rapide, avec une sonde de probabilité. NKENTSEU_LIKELY et NKENTSEU_LOGGER_MIN_LEVEL du fragment
// n'existent pas dans NKLogger ; on teste directement.
NKENTSEU_LOGGER_FAST_CALL void SurMessageRecu(int niveau, const char *message, int minimum, nk_int32 &traites) {
	if (niveau >= minimum) {
		++traites;
		(void)message;
	}
}
// [/extrait]

int main() {
	// [extrait:fonctions_c_usage]
	Logger_Initialize("ApiC");
	Logger_SetLogLevel(static_cast<int>(NkLogLevel::NK_LogLevel_Info));
	Logger_LogInfo("fonction C exportée");
	Logger_LogError("une erreur par la fonction C");
	NkPrintln("niveau lu : {}", Logger_GetLogLevel());
	Logger_Shutdown();
	// [/extrait]

	// [extrait:classe_usage]
	{
		GestionnaireDeJournal gestionnaire;
		NkPrintln("initialisé avant : {}", gestionnaire.EstInitialise() ? "oui" : "non");
		(void)gestionnaire.Initialiser("MonGestionnaire");
		gestionnaire.JournalRapide("un");
		gestionnaire.JournalRapide("deux");
		gestionnaire.FixerNiveau(3);
		NkPrintln("nom {}, niveau {}, messages {}, initialisé {}", gestionnaire.Nom(), gestionnaire.Niveau(), gestionnaire.Messages(),
			gestionnaire.EstInitialise() ? "oui" : "non");
	}
	// [/extrait]

	// [extrait:alignement_usage]
	{
		EntreeDeLot entree;
		const nk_uint8 *debut = reinterpret_cast<const nk_uint8 *>(&entree);
		NkPrintln("EntreeDeLot : taille {}, alignement {}, décalage du fil {}, du message {}", static_cast<nk_uint64>(sizeof(EntreeDeLot)),
			static_cast<nk_uint64>(alignof(EntreeDeLot)), static_cast<nk_uint64>(reinterpret_cast<const nk_uint8 *>(&entree.fil) - debut),
			static_cast<nk_uint64>(reinterpret_cast<const nk_uint8 *>(&entree.message) - debut));
	}
	// [/extrait]

	// [extrait:modes_usage]
	// Exemple 4 à 6 : les modes de construction se lisent par le préprocesseur. NKENTSEU_LOGGER_API est vide en mode
	// statique (ce que fait cet exemple) et en mode « tout dans un », décoré export en mode DLL.
#if defined(NKENTSEU_LOGGER_BUILD_SHARED_LIB)
	NkPrintln("mode de construction : DLL (export)");
#elif defined(NKENTSEU_LOGGER_STATIC_LIB)
	NkPrintln("mode de construction : bibliothèque statique");
#elif defined(NKENTSEU_LOGGER_HEADER_ONLY)
	NkPrintln("mode de construction : en-têtes seuls");
#else
	NkPrintln("mode de construction : par défaut (import)");
#endif
	// [/extrait]

	// [extrait:macros_usage]
	// Les macros que la page cite, présentes ou absentes (mesuré à la compilation).
	{
		nk_int32 presentes = 0;
		nk_int32 absentes = 0;
#define NK_SONDE(macro, nom) \
	do { \
		NkPrintln("  {} : {}", nom, macro ? "présente" : "absente"); \
		(macro) ? ++presentes : ++absentes; \
	} while (0)
#ifdef NKENTSEU_LOGGER_EXTERN_C_BEGIN
		NK_SONDE(true, "NKENTSEU_LOGGER_EXTERN_C_BEGIN");
#else
		NK_SONDE(false, "NKENTSEU_LOGGER_EXTERN_C_BEGIN");
#endif
#ifdef NKENTSEU_EXTERN_C_BEGIN
		NK_SONDE(true, "NKENTSEU_EXTERN_C_BEGIN");
#else
		NK_SONDE(false, "NKENTSEU_EXTERN_C_BEGIN");
#endif
#ifdef NKENTSEU_DEPRECATED_MESSAGE
		NK_SONDE(true, "NKENTSEU_DEPRECATED_MESSAGE");
#else
		NK_SONDE(false, "NKENTSEU_DEPRECATED_MESSAGE");
#endif
#ifdef NKENTSEU_LIKELY
		NK_SONDE(true, "NKENTSEU_LIKELY");
#else
		NK_SONDE(false, "NKENTSEU_LIKELY");
#endif
#ifdef NKENTSEU_LOGGER_MIN_LEVEL
		NK_SONDE(true, "NKENTSEU_LOGGER_MIN_LEVEL");
#else
		NK_SONDE(false, "NKENTSEU_LOGGER_MIN_LEVEL");
#endif
#ifdef NKENTSEU_LOGGER_API_NO_INLINE
		NK_SONDE(true, "NKENTSEU_LOGGER_API_NO_INLINE");
#else
		NK_SONDE(false, "NKENTSEU_LOGGER_API_NO_INLINE");
#endif
#undef NK_SONDE
		NkPrintln("{} présentes, {} absentes", presentes, absentes);
	}
	// [/extrait]

	// [extrait:rapide_usage]
	{
		nk_int32 traites = 0;
		SurMessageRecu(1, "ignoré", 2, traites);
		SurMessageRecu(3, "traité", 2, traites);
		SurMessageRecu(2, "traité aussi", 2, traites);
		NkPrintln("appel rapide : {} messages traités sur 3", traites);
	}
	// [/extrait]
	return 0;
}
