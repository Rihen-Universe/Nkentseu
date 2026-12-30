/**
 * @file api_noyau.cpp
 * @brief Exemple de la documentation (NKCore) : NkCoreApi.h, les macros de visibilité des symboles du module, d'après les
 *        fragments de a_compiler/NkCoreApi.md rendus compilables : fonctions C exportées, classe exportée avec dépréciation et
 *        inline forcé, alignement, mode de construction.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à api_noyau.attendu.
 *          Les fragments CMake (exemples 3 et 4) restent dans la page ; CoreManager et ses en-têtes n'existent pas : une classe
 *          du même genre est écrite ici.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCore/NkCoreApi.h"
#include "NKCore/NkTypes.h"
#include "NKPlatform/NkPlatformExport.h"
#include "NKPlatform/NkArchDetect.h"
#include "NKPlatform/NkCompilerDetect.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

// [extrait:fonctions_c]
// Des fonctions C publiques. NKENTSEU_CORE_EXTERN_C_BEGIN n'existe pas : le lien C vient de NKPlatform avec
// NKENTSEU_EXTERN_C_BEGIN / _END ; NKENTSEU_CORE_API reste devant chaque déclaration.
NKENTSEU_EXTERN_C_BEGIN
NKENTSEU_CORE_API void Core_Initialize(void);
NKENTSEU_CORE_API void Core_Shutdown(void);
NKENTSEU_CORE_API nk_int32 Core_GetVersion(void);
NKENTSEU_EXTERN_C_END

static nk_int32 gInitialise = 0;
void Core_Initialize(void) {
	gInitialise = 1;
}
void Core_Shutdown(void) {
	gInitialise = 0;
}
nk_int32 Core_GetVersion(void) {
	return 0x010200; // version 1.2.0 codée en hexadécimal
}
// [/extrait]

// [extrait:classe]
// Une classe exportée : NKENTSEU_CORE_CLASS_EXPORT sur la classe, NKENTSEU_CORE_API_FORCE_INLINE sur la méthode critique.
// La dépréciation s'écrit avec NKENTSEU_DEPRECATED de NKPlatform : NKENTSEU_DEPRECATED_MESSAGE(msg), citée par la
// page, n'est définie nulle part (défaut du code, voir la note de la page).
class NKENTSEU_CORE_CLASS_EXPORT GestionnaireNoyau {
	public:
		GestionnaireNoyau() : mInitialise(false) {}
		~GestionnaireNoyau() { Arreter(); }

		NKENTSEU_DEPRECATED bool Initialiser(const char *chemin) {
			(void)chemin;
			mInitialise = true;
			return true;
		}
		bool InitialiserAvecConfig(nk_int32 niveau) {
			mNiveau = niveau;
			mInitialise = true;
			return true;
		}
		void Arreter() { mInitialise = false; }
		bool EstInitialise() const { return mInitialise; }
		NKENTSEU_CORE_API_FORCE_INLINE nk_int32 Version() const { return 0x010200; }
		nk_int32 Niveau() const { return mNiveau; }

	private:
		bool mInitialise;
		nk_int32 mNiveau = 0;
};
// [/extrait]

// [extrait:alignement]
// Alignement par la macro de NKPlatform (sans la dupliquer). Le fragment mettait NKENTSEU_ALIGN_32 AVANT
// NKENTSEU_CORE_CLASS_EXPORT ; l'ordre « struct NKENTSEU_ALIGN_32 NOM » fonctionne ici.
struct NKENTSEU_ALIGN_32 TamponSimd {
	nk_float32 donnees[16]; // 64 octets, alignés pour AVX
};
// [/extrait]

// [extrait:mode]
// Le mode de construction du module, lu par les macros qu'NkCoreApi.h reconnaît. L'exemple est construit avec
// NKENTSEU_CORE_STATIC_LIB (c'est le cas de la construction de la documentation).
const char *ModeDeConstruction() {
#if defined(NKENTSEU_CORE_BUILD_SHARED_LIB)
	return "bibliothèque partagée (export)";
#elif defined(NKENTSEU_CORE_STATIC_LIB)
	return "bibliothèque statique";
#elif defined(NKENTSEU_CORE_HEADER_ONLY)
	return "en-têtes seuls";
#else
	return "import de bibliothèque partagée (par défaut)";
#endif
}
// [/extrait]

int main() {
	// [extrait:fonctions_c_usage]
	Core_Initialize();
	NkPrintln("initialisé : {}, version : 0x{:06X}", gInitialise, static_cast<nk_uint32>(Core_GetVersion()));
	Core_Shutdown();
	NkPrintln("après Core_Shutdown : {}", gInitialise);
	// [/extrait]

	// [extrait:classe_usage]
	{
		GestionnaireNoyau gestionnaire;
		NkPrintln("avant : {}", gestionnaire.EstInitialise() ? "initialisé" : "non initialisé");
		gestionnaire.InitialiserAvecConfig(3);
		NkPrintln("après InitialiserAvecConfig(3) : {}, niveau {}, version 0x{:06X}", gestionnaire.EstInitialise() ? "initialisé" : "non initialisé",
			gestionnaire.Niveau(), static_cast<nk_uint32>(gestionnaire.Version()));
		gestionnaire.Arreter();
		NkPrintln("après Arreter : {}", gestionnaire.EstInitialise() ? "initialisé" : "non initialisé");
		// gestionnaire.Initialiser("config.ini") compilerait avec un avertissement de dépréciation : on ne l'appelle pas.
	}
	// [/extrait]

	// [extrait:alignement_usage]
	{
		TamponSimd tampon;
		NkPrintln("taille du tampon : {} octets, alignement 32 : {}", static_cast<nk_uint32>(sizeof(tampon)), (reinterpret_cast<uintptr>(&tampon) % 32) == 0 ? "oui" : "non");
	}
	// [/extrait]

	// [extrait:mode_usage]
	NkPrintln("mode de construction de NKCore : {}", ModeDeConstruction());
	// [/extrait]
	return 0;
}
