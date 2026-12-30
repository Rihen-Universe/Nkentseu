/**
 * @file types.cpp
 * @brief Exemple de la documentation (NKCore) : NkTypes, d'après les fragments de NkTypes.h (a_compiler/NkTypes.md) rendus
 *        compilables : types de taille fixe, NkByte, identifiants, conversions d'endianness, précision des réels, limites.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à types.attendu.
 *          L'exemple 4 d'origine envoyait un paquet sur un socket (send, recv, memcpy, <cstring>) : on garde seulement la
 *          conversion d'endianness et l'on relit les octets obtenus.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

// [extrait:entiers]
// Exemple 1 : types de taille garantie, alias courts, alias nk_. GenerateUniqueId n'existe pas : un simple compteur.
nk_uint64 GenererIdentifiant() {
	static nk_uint64 prochain = 1000;
	return prochain++;
}
void TraiterDonnees() {
	int8 petite = -128;
	uint32 compteur = 0;
	int64 grande = 9223372036854775807LL;
	u32 rapide = 0; // alias court, équivalent à uint32 (déconseillé dans une API publique)
	nk_uint64 identifiant = GenererIdentifiant();
	NkPrintln("petite {}, compteur {}, grande {}, rapide {}, identifiant {}", static_cast<nk_int32>(petite), compteur, grande, rapide, identifiant);
}
// [/extrait]

// [extrait:octet]
// Exemple 2 : l'enveloppe NkByte pour les opérations sur les bits, utilisable à la compilation.
constexpr NkByte CalculerDrapeaux() {
	NkByte drapeaux = NkByte::From(0xFF);
	drapeaux = drapeaux & NkByte::From(0x0F); // garde le quartet bas
	drapeaux = drapeaux | NkByte::From(0x80); // lève le bit 7
	drapeaux = drapeaux << 2;               // décalage à gauche
	return drapeaux;
}
// [/extrait]

// [extrait:identifiants]
// Exemple 3 : identifiants et handles. LoadResource et ComputeHash du fragment n'existent pas ; un hachage simple les remplace.
class GestionnaireRessources {
	public:
		using Handle = core::NkHandle;
		using Identifiant = core::NkID64;

		Handle Creer(const char *nom) {
			const Identifiant id = Hacher(nom);
			const Handle handle = static_cast<Handle>(id);
			if (handle != core::INVALID_HANDLE) {
				++mCreees;
			}
			return handle;
		}
		bool EstValide(Handle handle) const { return handle != core::INVALID_HANDLE; }
		nk_uint32 Creees() const { return mCreees; }

	private:
		static Identifiant Hacher(const char *texte) {
			Identifiant h = 14695981039346656037ULL; // FNV-1a 64 bits
			while (*texte) {
				h ^= static_cast<nk_uint8>(*texte++);
				h *= 1099511628211ULL;
			}
			return h;
		}
		nk_uint32 mCreees = 0;
};
// [/extrait]

// [extrait:endianness]
// Exemple 4 : conversion d'endianness. NkToBigEndianXX échange les octets sur une machine little-endian (la nôtre)
// et ne fait rien sur une big-endian. Le fragment relisait avec NkFromBigEndianXX (ancien NkToLittleEndianXX, renommé
// le 29/12/2026 parce que ce nom mentait), qui est ici le même échange (symétrique) ; on relit donc avec NkToBigEndianXX.
struct EnteteReseau {
	uint16 magique;
	uint32 tailleCharge;
	uint64 horodatage;
};
EnteteReseau Emettre(uint32 taille, uint64 horodatage) {
	EnteteReseau e;
	e.magique = NkToBigEndian16(static_cast<uint16>(0xABCD));
	e.tailleCharge = NkToBigEndian32(taille);
	e.horodatage = NkToBigEndian64(horodatage);
	return e;
}
EnteteReseau Recevoir(const EnteteReseau &recu) {
	EnteteReseau e;
	e.magique = NkToBigEndian16(recu.magique);
	e.tailleCharge = NkToBigEndian32(recu.tailleCharge);
	e.horodatage = NkToBigEndian64(recu.horodatage);
	return e;
}
// [/extrait]

// [extrait:reels]
// Exemple 5 : les réels de précision configurable (float32 par défaut, float64 avec NKENTSEU_MATH_USE_DOUBLE avant
// l'inclusion). sqrt vient de la bibliothèque standard, interdite ici : une racine par la méthode de Newton.
math::NkReal Racine(math::NkReal x) {
	math::NkReal r = x > 1 ? x : static_cast<math::NkReal>(1);
	for (int i = 0; i < 30; ++i) {
		r = (r + x / r) / 2;
	}
	return r;
}
math::NkReal Distance(math::NkReal x1, math::NkReal y1, math::NkReal x2, math::NkReal y2) {
	const math::NkReal dx = x2 - x1;
	const math::NkReal dy = y2 - y1;
	return Racine(dx * dx + dy * dy);
}
math::NkRadians EnRadians(math::NkDegrees degres) {
	constexpr math::NkReal DegVersRad = static_cast<math::NkReal>(3.14159265358979323846 / 180.0);
	return degres * DegVersRad;
}
// [/extrait]

// [extrait:limites]
// Exemple 6 : limites et valeurs spéciales. NK_FOUNDATION_LOG_* écrit sur la sortie d'erreur (instable) : on rend un texte.
const char *Valider(nk_int64 valeur, nk_size index) {
	if (valeur < NKENTSEU_INT32_MIN || valeur > NKENTSEU_INT32_MAX) {
		return "valeur hors de l'intervalle int32";
	}
	if (index == NKENTSEU_INVALID_INDEX) {
		return "index invalide";
	}
	void *pointeur = NK_NULL;
	if (pointeur == NK_NULL) {
		return "valide, le pointeur est nul comme prévu";
	}
	return "inattendu";
}
// [/extrait]

// [extrait:somme]
// Exemple 7 : une somme de contrôle qui dépend de l'architecture. memcpy du fragment est remplacé par un assemblage
// à la main des octets (le résultat ne change pas selon l'endianness : on lit toujours petit-boutiste).
uint64 SommeDeControle(const uint8 *donnees, usize taille) {
	uint64 hachage = 0;
#if defined(NKENTSEU_ARCH_64BIT)
	for (usize i = 0; i + 8 <= taille; i += 8) {
		uint64 bloc = 0;
		for (usize k = 0; k < 8; ++k) {
			bloc |= static_cast<uint64>(donnees[i + k]) << (8 * k);
		}
		hachage ^= bloc;
		hachage = (hachage << 5) | (hachage >> 59);
	}
#else
	for (usize i = 0; i < taille; ++i) {
		hachage ^= donnees[i];
		hachage = (hachage << 3) | (hachage >> 61);
	}
#endif
	return hachage;
}
// [/extrait]

int main() {
	// [extrait:entiers_usage]
	TraiterDonnees();
	// [/extrait]

	// [extrait:octet_usage]
	constexpr NkByte resultat = CalculerDrapeaux();
	const uint8 valeur = static_cast<uint8>(resultat);
	const NkByte depuisEntier = NkByte::From(42);
	const NkByte depuisLong = NkByte::From(1000L); // tronqué à 0xE8 (232)
	NkPrintln("drapeaux {}, depuis 42 : {}, depuis 1000 : {}", static_cast<nk_uint32>(valeur), static_cast<nk_uint32>(static_cast<uint8>(depuisEntier)),
		static_cast<nk_uint32>(static_cast<uint8>(depuisLong)));
	// [/extrait]

	// [extrait:identifiants_usage]
	GestionnaireRessources gestionnaire;
	const auto h1 = gestionnaire.Creer("texture");
	const auto h2 = gestionnaire.Creer("texture");
	const auto h3 = gestionnaire.Creer("son");
	NkPrintln("créées : {}, même nom même handle : {}, noms différents : {}, valide : {}", gestionnaire.Creees(), h1 == h2 ? "oui" : "non",
		h1 != h3 ? "oui" : "non", gestionnaire.EstValide(h1) ? "oui" : "non");
	NkPrintln("handle invalide : {}, valide : {}", core::INVALID_HANDLE == 0 ? "0" : "autre", gestionnaire.EstValide(core::INVALID_HANDLE) ? "oui" : "non");
	// [/extrait]

	// [extrait:endianness_usage]
	const EnteteReseau emis = Emettre(1500, 0x0102030405060708ULL);
	const uint8 *octets = reinterpret_cast<const uint8 *>(&emis.magique);
	NkPrintln("premiers octets du magique sur le fil : {} {}", static_cast<nk_uint32>(octets[0]), static_cast<nk_uint32>(octets[1]));
	const EnteteReseau relu = Recevoir(emis);
	NkPrintln("relu : magique {}, taille {}, horodatage {}", static_cast<nk_uint32>(relu.magique), relu.tailleCharge, relu.horodatage);
	// [/extrait]

	// [extrait:reels_usage]
	NkPrintln("distance (0,0)-(3,4) = {}", static_cast<double>(Distance(0, 0, 3, 4)));
	NkPrintln("90 degrés = {} rad (au millième : {})", static_cast<double>(EnRadians(90)), static_cast<nk_int32>(EnRadians(90) * 1000));
	NkPrintln("taille d'un NkReal : {} octets", static_cast<nk_uint32>(sizeof(math::NkReal)));
	// [/extrait]

	// [extrait:limites_usage]
	NkPrintln("{}", Valider(5, 3));
	NkPrintln("{}", Valider(5000000000LL, 3));
	NkPrintln("{}", Valider(5, NKENTSEU_INVALID_INDEX));
	// [/extrait]

	// [extrait:somme_usage]
	const uint8 charge[16] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};
	NkPrintln("somme de contrôle : {}", SommeDeControle(charge, 16));
	// [/extrait]
	return 0;
}
