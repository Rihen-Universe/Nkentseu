/**
 * @file plateforme.cpp
 * @brief Exemple de la documentation (NKCore) : NkPlatform, d'après les fragments de NkPlatform.h (a_compiler/NkPlatform.md)
 *        rendus compilables : choix d'un algorithme selon le processeur, mémoire alignée, localisation du source, type de
 *        plateforme, rapport système.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à plateforme.attendu.
 *          Les caractéristiques de la machine (nombre de cœurs, mémoire, instructions SIMD) changent d'un ordinateur à l'autre :
 *          l'exemple n'affiche que des invariants (« non vide », « cohérent »), jamais ces valeurs.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCore/NkPlatform.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

// [extrait:simd]
// Exemple 1 : choisir une implémentation selon le processeur. Les quatre produits scalaires sont écrits ici, et la
// sélection suit l'ordre de préférence du fragment. NkMath.h n'est pas nécessaire.
static nk_float32 ProduitScalaire_Scalaire(const nk_float32 *a, const nk_float32 *b, nk_size n) {
	nk_float32 somme = 0;
	for (nk_size i = 0; i < n; ++i) {
		somme += a[i] * b[i];
	}
	return somme;
}
// Les variantes « SIMD » appellent la version de base : seul le choix nous intéresse ici, pas l'optimisation.
static nk_float32 ProduitScalaire_AVX2(const nk_float32 *a, const nk_float32 *b, nk_size n) { return ProduitScalaire_Scalaire(a, b, n); }
static nk_float32 ProduitScalaire_SSE4(const nk_float32 *a, const nk_float32 *b, nk_size n) { return ProduitScalaire_Scalaire(a, b, n); }
static nk_float32 ProduitScalaire_NEON(const nk_float32 *a, const nk_float32 *b, nk_size n) { return ProduitScalaire_Scalaire(a, b, n); }
using FnProduit = nk_float32 (*)(const nk_float32 *, const nk_float32 *, nk_size);
static FnProduit gImplementation = nullptr;
static const char *gNomChoisi = "aucun";
void InitialiserProduit() {
	const platform::NkPlatformInfo *info = NkGetPlatformInfo();
	if (info->hasAVX2) {
		gImplementation = ProduitScalaire_AVX2;
		gNomChoisi = "AVX2";
	} else if (info->hasSSE4_2) {
		gImplementation = ProduitScalaire_SSE4;
		gNomChoisi = "SSE4.2";
	} else if (info->hasNEON) {
		gImplementation = ProduitScalaire_NEON;
		gNomChoisi = "NEON";
	} else {
		gImplementation = ProduitScalaire_Scalaire; // repli universel
		gNomChoisi = "scalaire";
	}
}
nk_float32 ProduitScalaire(const nk_float32 *a, const nk_float32 *b, nk_size n) {
	if (!gImplementation) {
		InitialiserProduit();
	}
	return gImplementation(a, b, n);
}
// [/extrait]

// [extrait:alignee]
// Exemple 2 : mémoire alignée. Les intrinsèques AVX du fragment (immintrin.h) ne sont pas nécessaires pour montrer
// l'allocation : on construit l'objet sur place dans la mémoire alignée, on s'en sert, puis on le détruit et on libère.
struct alignas(32) TamponSimd {
	nk_float32 donnees[8];
	static TamponSimd *Creer() {
		nk_ptr ptr = memory::NkAllocateAligned(sizeof(TamponSimd), alignof(TamponSimd));
		if (!ptr) {
			return nullptr;
		}
		return memory::NkConstructAligned<TamponSimd>(ptr);
	}
	void Detruire() {
		memory::NkDestroyAligned(this);
		memory::NkFreeAligned(this);
	}
	void ChargerEtAjouter(const nk_float32 *source) {
		for (nk_int32 i = 0; i < 8; ++i) {
			donnees[i] += source[i];
		}
	}
};
// [/extrait]

// [extrait:localisation]
// Exemple 3 : la localisation du source. Le fragment écrivait NK_LOG_WITH_LOCATION avec NK_FOUNDATION_LOG_*, qui écrit sur
// la sortie d'erreur avec le chemin du fichier ; on compose ici un texte sans chemin ni numéro de ligne.
NkString DecrireLocalisation(platform::NkSourceLocation loc = NkCurrentSourceLocation) {
	NkString texte = "dans ";
	texte += loc.FunctionName();
	texte += (loc.Line() > 0 ? ", ligne connue" : ", ligne inconnue");
	texte += (loc.FileName()[0] != 0 ? ", fichier connu" : ", fichier inconnu");
	return texte;
}
bool SeConnecter(const char *hote, nk_int32 port) {
	NkPrintln("{} : connexion à {}:{}", DecrireLocalisation().CStr(), hote != nullptr ? hote : "(nul)", port);
	if (!hote || hote[0] == '\0') {
		NkPrintln("{} : hôte invalide", DecrireLocalisation().CStr());
		return false;
	}
	return true;
}
// [/extrait]

// [extrait:adaptation]
// Exemple 4 : adapter le comportement selon le type de plateforme. NkIsMobile et NkIsEmbedded sont vraies ou fausses
// selon la machine de construction : on décrit la stratégie retenue sans l'afficher.
const char *StrategieDeChargement() {
	if (NkIsMobile()) {
		return "asynchrone";
	} else if (NkIsEmbedded()) {
		return "minimale";
	} else {
		return "synchrone avec cache";
	}
}
const char *NiveauDeQualite() {
	const platform::NkPlatformInfo *info = NkGetPlatformInfo();
	constexpr nk_uint64 SEUIL_HAUT = 4ULL * 1024 * 1024 * 1024; // 4 Go
	if (info->availableMemory >= SEUIL_HAUT) {
		return "haute";
	} else if (info->availableMemory >= SEUIL_HAUT / 4) {
		return "moyenne";
	}
	return "basse";
}
// [/extrait]

// [extrait:rapport]
// Exemple 5 : un rapport système. std::string et std::to_string sont remplacés par NkString::Format (style printf).
NkString GenererRapport() {
	const platform::NkPlatformInfo *info = NkGetPlatformInfo();
	NkString rapport = "=== Rapport système ===\n";
	rapport += "OS : ";
	rapport += info->osName;
	rapport += "\nProcesseur : ";
	rapport += info->archName;
	rapport += NkString::Format(" (%u cœurs, %u fils)\n", info->cpuCoreCount, info->cpuThreadCount);
	rapport += NkString::Format("Mémoire : %u Mo au total\n", static_cast<nk_uint32>(info->totalMemory / (1024 * 1024)));
	rapport += "SIMD :";
	if (info->hasSSE2) {
		rapport += " SSE2";
	}
	if (info->hasAVX2) {
		rapport += " AVX2";
	}
	if (info->hasNEON) {
		rapport += " NEON";
	}
	rapport += "\n";
	rapport += info->isDebugBuild ? "Construction : débogage\n" : "Construction : production\n";
	return rapport;
}
// [/extrait]

int main() {
	// [extrait:simd_usage]
	{
		const nk_float32 a[4] = {1, 2, 3, 4};
		const nk_float32 b[4] = {10, 20, 30, 40};
		NkPrintln("produit scalaire : {}", ProduitScalaire(a, b, 4));
		NkPrintln("implémentation choisie parmi quatre : {}", gNomChoisi[0] != 'a' ? "oui" : "non");
		const platform::NkPlatformInfo *info = NkGetPlatformInfo();
		NkPrintln("AVX2 implique SSE4.2 : {}", (!info->hasAVX2 || info->hasSSE4_2) ? "oui" : "non");
	}
	// [/extrait]

	// [extrait:alignee_usage]
	{
		TamponSimd *tampon = TamponSimd::Creer();
		if (tampon) {
			for (nk_int32 i = 0; i < 8; ++i) {
				tampon->donnees[i] = 0;
			}
			const nk_float32 entree[8] = {1, 2, 3, 4, 5, 6, 7, 8};
			tampon->ChargerEtAjouter(entree);
			NkPrintln("aligné sur 32 octets : {}, dernier élément : {}", (reinterpret_cast<uintptr>(tampon) % 32) == 0 ? "oui" : "non", tampon->donnees[7]);
			tampon->Detruire();
		}
	}
	// [/extrait]

	// [extrait:localisation_usage]
	NkPrintln("connexion valide : {}", SeConnecter("exemple.com", 443) ? "oui" : "non");
	NkPrintln("connexion invalide : {}", SeConnecter("", 80) ? "oui" : "non");
	// [/extrait]

	// [extrait:adaptation_usage]
	NkPrintln("stratégie de chargement décrite : {}", StrategieDeChargement()[0] != 0 ? "oui" : "non");
	NkPrintln("niveau de qualité décrit : {}", NiveauDeQualite()[0] != 0 ? "oui" : "non");
	// [/extrait]

	// [extrait:rapport_usage]
	{
		const NkString rapport = GenererRapport();
		const platform::NkPlatformInfo *info = NkGetPlatformInfo();
		NkPrintln("rapport non vide : {}, commence par l'en-tête : {}", rapport.Length() > 0 ? "oui" : "non", rapport.Find("=== Rapport système ===") == 0 ? "oui" : "non");
		NkPrintln("au moins un cœur : {}, mémoire totale connue : {}, nom de système non vide : {}", info->cpuCoreCount >= 1 ? "oui" : "non",
			info->totalMemory > 0 ? "oui" : "non", info->osName[0] != 0 ? "oui" : "non");
		NkPrintln("taille de ligne de cache plausible (16 à 256) : {}", (info->cacheLineSize >= 16 && info->cacheLineSize <= 256) ? "oui" : "non");
	}
	// [/extrait]
	return 0;
}
