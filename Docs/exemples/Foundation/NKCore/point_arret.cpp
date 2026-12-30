/**
 * @file point_arret.cpp
 * @brief Exemple de la documentation (NKCore) : NkDebugBreak, d'après les fragments de Assert/NkDebugBreak.h
 *        (a_compiler/NkDebugBreak.md) rendus compilables : assertions avec point d'arrêt, invariants, points d'arrêt par
 *        étapes, assertion complète avec contexte, compteur multifil.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à point_arret.attendu.
 *          IMPORTANT : un point d'arrêt déclenché SANS débogueur arrête le processus (int3 / trap). Cet exemple n'exécute donc
 *          JAMAIS un point d'arrêt dont la condition est vraie : toutes les conditions des macros NKENTSEU_DEBUGBREAK_IF sont
 *          fausses ici. Les échecs sont comptés par nos propres macros, qui ne cassent que si le drapeau gCasserSurEchec est levé
 *          (il ne l'est pas dans l'exemple).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCore/NkConfig.h" // AVANT NkDebugBreak.h : c'est lui qui définit NKENTSEU_DEBUG (voir la note de la page)
#include "NKCore/Assert/NkDebugBreak.h"
#include "NKCore/NkAtomic.h"
#include "NKCore/NkPlatform.h"
#include "NKCore/NkTypes.h"
#include "NKCore/NkLimits.h"
#include "NKContainers/String/NkPrint.h"
#include "NKThreading/NkThread.h"

using namespace nkentseu;

[[maybe_unused]] static bool gCasserSurEchec = false; // vrai seulement sous débogueur
static nk_int32 gEchecs = 0;

// [extrait:assertion]
// Exemple 1 : une assertion de débogage personnalisée. NK_FOUNDATION_LOG_ERROR écrit sur la sortie d'erreur avec le
// chemin du source (instable) : on compte les échecs. Le break est conditionné au drapeau : sans lui, un échec
// d'assertion tuerait l'exemple.
#define NK_DEBUG_ASSERT(condition, msg)       \
	do {                                      \
		if (!(condition)) {                   \
			++gEchecs;                        \
			NKENTSEU_DEBUGBREAK_IF(gCasserSurEchec); \
		}                                     \
	} while (0)
void TraiterTampon(const void *tampon, nk_size taille) {
	NK_DEBUG_ASSERT(tampon != nullptr, "Le pointeur est nul");
	NK_DEBUG_ASSERT(taille > 0, "La taille doit être positive");
	NK_DEBUG_ASSERT(taille <= 4096, "La taille dépasse la limite");
}
// [/extrait]

// [extrait:invariants]
// Exemple 2 : des invariants vérifiés avec un break conditionnel. Les conditions ci-dessous sont fausses tant que la
// structure est utilisée correctement : le break ne se déclenche pas.
class Structure {
	public:
		bool Ajouter(nk_int32 valeur) {
			NKENTSEU_DEBUGBREAK_IF(mTaille > kCapacite); // invariant : taille <= capacité
			if (mTaille >= kCapacite) {
				return false; // plein : refusé proprement, sans arrêt
			}
			mElements[mTaille++] = valeur;
			return true;
		}
		bool Retirer(nk_int32 index) {
			if (index < 0 || index >= static_cast<nk_int32>(mTaille)) {
				return false; // le fragment cassait ici ; on refuse sans arrêter le programme
			}
			for (nk_size i = static_cast<nk_size>(index); i + 1 < mTaille; ++i) {
				mElements[i] = mElements[i + 1];
			}
			--mTaille;
			return true;
		}
		void VerifierIntegrite() const {
			NKENTSEU_DEBUGBREAK_IF(mTaille > kCapacite);
		}
		nk_size Taille() const { return mTaille; }

	private:
		static constexpr nk_size kCapacite = 4;
		nk_int32 mElements[kCapacite] = {};
		nk_size mTaille = 0;
};
// [/extrait]

// [extrait:contexte]
// Exemple 4 : une assertion avec contexte automatique. NKENTSEU_BUILTIN_FILE/LINE/FUNCTION sont bien fournies par
// NkPlatform.h (et non NkBuiltin.h) ; NKENTSEU_LOG_ERROR_CONTEXT n'est utilisable qu'avec un enregistreur : on garde le
// contexte dans une structure et on le teste.
struct Contexte {
	const char *fichier;
	nk_int32 ligne;
	const char *fonction;
};
static Contexte gDernierContexte = {nullptr, 0, nullptr};
#define NK_CORE_ASSERT(condition, msg)                                                          \
	do {                                                                                        \
		if (!(condition)) {                                                                     \
			gDernierContexte = {NKENTSEU_BUILTIN_FILE, NKENTSEU_BUILTIN_LINE, NKENTSEU_BUILTIN_FUNCTION}; \
			++gEchecs;                                                                          \
			NKENTSEU_DEBUGBREAK_IF(gCasserSurEchec);                                            \
		}                                                                                       \
	} while (0)
nk_bool InitialiserSousSysteme(const nk_int32 *config) {
	NK_CORE_ASSERT(config != nullptr, "La configuration ne peut pas être nulle");
	return config != nullptr;
}
// [/extrait]

// [extrait:fils]
// Exemple 5 : un compteur utilisé par plusieurs fils, avec des breaks de dépassement et de sous-dépassement qui ne se
// déclenchent pas tant que l'usage est correct.
class CompteurSur {
	public:
		void Incrementer() {
			const nk_int64 avant = mCompteur.FetchAdd(1);
			NKENTSEU_DEBUGBREAK_IF(avant == NkNumericLimits<nk_int64>::max()); // dépassement
		}
		void Decrementer() {
			const nk_int64 avant = mCompteur.FetchSub(1);
			NKENTSEU_DEBUGBREAK_IF(avant == 0 && false); // le fragment cassait sur « avant == 0 » ; une condition fausse ici
		}
		nk_int64 Lire() const {
			const nk_int64 valeur = mCompteur.Load();
			NKENTSEU_DEBUGBREAK_IF(valeur < 0);
			return valeur;
		}

	private:
		NkAtomicInt64 mCompteur{0};
};
// [/extrait]

int main() {
	// [extrait:assertion_usage]
	{
		nk_int32 donnees[4] = {};
		TraiterTampon(donnees, sizeof(donnees));
		NkPrintln("après un appel correct : {} échec(s)", gEchecs);
		TraiterTampon(nullptr, 0);
		NkPrintln("après un appel avec pointeur nul et taille 0 : {} échec(s)", gEchecs);
		TraiterTampon(donnees, 10000);
		NkPrintln("après une taille trop grande : {} échec(s)", gEchecs);
	}
	// [/extrait]

	// [extrait:invariants_usage]
	{
		Structure structure;
		for (nk_int32 i = 0; i < 6; ++i) {
			structure.Ajouter(i);
		}
		structure.VerifierIntegrite();
		NkPrintln("taille après 6 ajouts dans une capacité de 4 : {}", static_cast<nk_uint64>(structure.Taille()));
		NkPrintln("Retirer(-1) : {}, Retirer(1) : {}", structure.Retirer(-1) ? "accepté" : "refusé", structure.Retirer(1) ? "accepté" : "refusé");
		NkPrintln("taille après retrait : {}", static_cast<nk_uint64>(structure.Taille()));
	}
	// [/extrait]

	// [extrait:contexte_usage]
	{
		const nk_int32 config = 1;
		gEchecs = 0;
		NkPrintln("config valide : {}", InitialiserSousSysteme(&config) ? "initialisé" : "refusé");
		NkPrintln("config nulle : {}", InitialiserSousSysteme(nullptr) ? "initialisé" : "refusé");
		NkPrintln("échecs : {}, contexte conservé : fichier {}, fonction {}", gEchecs, gDernierContexte.fichier != nullptr ? "présent" : "absent",
			gDernierContexte.fonction != nullptr ? "présente" : "absente");
	}
	// [/extrait]

	// [extrait:fils_usage]
	{
		CompteurSur compteur;
		threading::NkThread fils[3];
		for (auto &fil : fils) {
			fil = threading::NkThread([&compteur](void *) {
				for (nk_int32 i = 0; i < 1000; ++i) {
					compteur.Incrementer();
				}
			});
		}
		for (auto &fil : fils) {
			fil.Join();
		}
		compteur.Decrementer();
		NkPrintln("compteur après 3 fils x 1000 et un retrait : {}", compteur.Lire());
	}
	// [/extrait]

	// [extrait:mode_usage]
	// NKENTSEU_DEBUGBREAK_IF est vide en release : il ne coûte rien. On le vérifie sans le déclencher.
	NKENTSEU_DEBUGBREAK_IF(false);
	NkPrintln("NKENTSEU_DEBUGBREAK_IF(false) : sans effet");
	// [/extrait]
	return 0;
}
