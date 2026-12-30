/**
 * @file api_threading.cpp
 * @brief Exemple de la documentation (NKThreading) : NkThreadingApi.h, les macros de visibilité des symboles du module,
 *        d'après les fragments de a_compiler/NkThreadingApi.md rendus compilables : fonctions C exportées, classe
 *        exportée, mode de construction, dépréciation, alignement sur une ligne de cache.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à api_threading.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKThreading/NkThreadingApi.h"
#include "NKThreading/NkThreadPool.h"
#include "NKPlatform/NkPlatformDetect.h"
#include "NKPlatform/NkPlatformExport.h"
#include "NKPlatform/NkArchDetect.h"
#include "NKPlatform/NkCompilerDetect.h"
#include "NKCore/NkAtomic.h"
#include "NKContainers/String/NkPrint.h"
#include "NKCore/NkTypes.h"

using namespace nkentseu;

// [extrait:fonctions_c]
// Des fonctions C publiques : NKENTSEU_EXTERN_C_BEGIN / _END (de NKPlatform, il n'y a pas de variante _THREADING_)
// et NKENTSEU_THREADING_API devant chaque déclaration.
NKENTSEU_EXTERN_C_BEGIN
// Initialisation du module
NKENTSEU_THREADING_API void Threading_Initialize(void);
// Libération des ressources
NKENTSEU_THREADING_API void Threading_Shutdown(void);
// Version du module
NKENTSEU_THREADING_API nk_uint32 Threading_GetVersion(void);
NKENTSEU_EXTERN_C_END

static nk_int32 gEtatInitialise = 0;

void Threading_Initialize(void) {
	gEtatInitialise = 1; // initialisation des primitives de threading
}

void Threading_Shutdown(void) {
	gEtatInitialise = 0; // nettoyage des ressources
}

nk_uint32 Threading_GetVersion(void) {
	return 0x010200; // version 1.2.0 encodée en hexadécimal
}
// [/extrait]

// [extrait:classe]
// Une classe exportée : l'export sur la classe, les macros d'inline sur les méthodes concernées. La bibliothèque
// standard n'étant pas utilisée, la tâche est un Task et les compteurs sont des NkAtomic.
namespace nkentseu {
	namespace threading {
		class NKENTSEU_THREADING_CLASS_EXPORT PoolMinimal {
			public:
				// Constructeur avec le nombre de fils de travail
				explicit PoolMinimal(nk_uint32 nombreDeFils) : mPool(nombreDeFils), mEnCours(true) {}

				// Destructeur virtuel pour un polymorphisme sûr
				virtual ~PoolMinimal() {
					Shutdown();
				}

				// Soumission d'une tâche
				void Submit(NkTask tache) {
					mPool.Enqueue([this, tache]() mutable {
						OnThreadStart();
						tache();
						OnThreadEnd();
					});
				}

				// Arrêt gracieux
				void Shutdown() {
					if (mEnCours.Load()) {
						mEnCours.Store(false);
						mPool.Shutdown();
					}
				}

				bool IsRunning() const {
					return mEnCours.Load();
				}

				// Fonction inline critique pour la performance
				NKENTSEU_THREADING_API_FORCE_INLINE nk_uint32 GetActiveThreadCount() const {
					return mDemarres.Load(NkMemoryOrder::NK_MemoryOrder_Relaxed) - mTermines.Load(NkMemoryOrder::NK_MemoryOrder_Relaxed);
				}

				// Fonction sans inline, pour le profilage et le débogage
				NKENTSEU_THREADING_API_NO_INLINE nk_uint32 DumpStatistics() const {
					return mDemarres.Load();
				}

			protected:
				// Points d'extension par héritage
				virtual void OnThreadStart() {
					mDemarres.FetchAdd(1);
				}
				virtual void OnThreadEnd() {
					mTermines.FetchAdd(1);
				}

			private:
				NkThreadPool mPool;
				NkAtomic<nk_uint32> mDemarres{0};
				NkAtomic<nk_uint32> mTermines{0};
				NkAtomic<nk_bool> mEnCours;
		};
	} // namespace threading
} // namespace nkentseu
// [/extrait]

// [extrait:mode]
// Le mode de construction du module, lu par les macros que NkThreadingApi.h reconnaît. Cet exemple est construit
// avec NKENTSEU_THREADING_STATIC_LIB (c'est le cas de la construction de la documentation).
const char *ModeDeConstruction() {
#if defined(NKENTSEU_THREADING_BUILD_SHARED_LIB)
	return "bibliothèque partagée (export)";
#elif defined(NKENTSEU_THREADING_STATIC_LIB)
	return "bibliothèque statique";
#elif defined(NKENTSEU_THREADING_HEADER_ONLY)
	return "en-têtes seuls";
#else
	return "import de bibliothèque partagée (par défaut)";
#endif
}

// Code propre à la plateforme : une branche est choisie à la compilation (le nom n'est pas affiché ici, pour que la
// sortie soit la même sur toutes les plateformes).
bool BrancheDePlateformeChoisie() {
#if defined(NKENTSEU_PLATFORM_WINDOWS)
	return true;
#elif defined(NKENTSEU_PLATFORM_LINUX)
	return true;
#elif defined(NKENTSEU_PLATFORM_MACOS)
	return true;
#else
	return false;
#endif
}
// [/extrait]

// [extrait:deprecation]
// Une ancienne API dépréciée et la nouvelle : NKENTSEU_DEPRECATED_MSG (de NKPlatform) porte le message. Appeler
// l'ancienne fonction produit un avertissement du compilateur ; l'exemple n'appelle que la nouvelle.
NKENTSEU_DEPRECATED_MSG("Utiliser Threading_SoumettreTache(tâche)")
NKENTSEU_THREADING_API nk_int32 Threading_SoumettreAncienne(nk_int32 valeur);

NKENTSEU_THREADING_API nk_int32 Threading_SoumettreTache(nk_int32 valeur);

nk_int32 Threading_SoumettreAncienne(nk_int32 valeur) {
	return valeur + 1;
}
nk_int32 Threading_SoumettreTache(nk_int32 valeur) {
	return valeur * 2;
}
// [/extrait]

// [extrait:alignement]
// Éviter le faux partage entre fils : chaque compteur sur sa propre ligne de cache de 64 octets. L'attribut sur la
// STRUCTURE n'aligne que la structure ; il faut l'attribut sur CHAQUE membre pour que chacun ait sa ligne.
struct NKENTSEU_ALIGN_64 CompteursSurLaStructure {
	nk_uint64 lectures;
	nk_uint64 ecritures;
	nk_uint64 erreurs;
};

struct CompteursAlignes {
	NKENTSEU_ALIGN_64 nk_uint64 lectures;   // décalage 0
	NKENTSEU_ALIGN_64 nk_uint64 ecritures;  // décalage 64
	NKENTSEU_ALIGN_64 nk_uint64 erreurs;    // décalage 128
};
// [/extrait]

int main() {
	// [extrait:fonctions_c_usage]
	Threading_Initialize();
	NkPrintln("initialisé : {}, version {:#x}", gEtatInitialise, Threading_GetVersion());
	Threading_Shutdown();
	NkPrintln("après Shutdown : {}", gEtatInitialise);
	// [/extrait]

	// [extrait:classe_usage]
	nkentseu::threading::PoolMinimal pool(3);
	for (nk_int32 i = 0; i < 20; ++i) {
		pool.Submit([]() {});
	}
	pool.Shutdown();
	NkPrintln("pool actif : {}, tâches démarrées {}, fils actifs après arrêt {}", pool.IsRunning() ? "oui" : "non",
	          pool.DumpStatistics(), pool.GetActiveThreadCount());
	// [/extrait]

	// [extrait:mode_usage]
	NkPrintln("mode de construction : {}", ModeDeConstruction());
	NkPrintln("branche de plateforme choisie : {}", BrancheDePlateformeChoisie() ? "oui" : "non");
	// [/extrait]

	// [extrait:deprecation_usage]
	NkPrintln("nouvelle API : {}", Threading_SoumettreTache(21));
	// [/extrait]

	// [extrait:alignement_usage]
	NkPrintln("attribut sur la structure : taille {} octets, décalage de 'ecritures' {}", sizeof(CompteursSurLaStructure),
	          static_cast<nk_size>(__builtin_offsetof(CompteursSurLaStructure, ecritures)));
	NkPrintln("attribut sur chaque membre : taille {} octets, décalage de 'ecritures' {}, de 'erreurs' {}", sizeof(CompteursAlignes),
	          static_cast<nk_size>(__builtin_offsetof(CompteursAlignes, ecritures)),
	          static_cast<nk_size>(__builtin_offsetof(CompteursAlignes, erreurs)));
	// [/extrait]
	return 0;
}
