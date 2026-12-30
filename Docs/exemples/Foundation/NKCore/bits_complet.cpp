/**
 * @file bits_complet.cpp
 * @brief Exemple de la documentation (NKCore) : NkBits, d'après les cinq fragments de NkBits.h (a_compiler/NkBits.md) rendus
 *        compilables : allocateur de slots, en-tête réseau, rotation de bits, champs de bits, alignement.
 * @details Complète bits.cpp (qui montre l'essentiel).
 *          Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à bits_complet.attendu.
 *          Les fragments utilisaient printf, memcpy, malloc/free, <cstring> et <cstdlib> (bibliothèque standard, interdite) :
 *          NkPrintln, une copie octet par octet et un petit tampon fixe les remplacent.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCore/NkBits.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

// [extrait:slots]
// Exemple 1 : un gestionnaire de 32 emplacements par masque de bits. NKENTSEU_ASSERT_MSG est remplacé par un simple
// test (l'assertion est le sujet de la page NkAssert). FindFirstSet rend un indice à partir de 0, et -1 si aucun bit.
class GestionnaireSlots {
	public:
		static constexpr nk_int32 MAX_SLOTS = 32;
		GestionnaireSlots() : mLibres(0xFFFFFFFFu) {}
		nk_int32 Allouer() {
			const nk_int32 slot = NkBits::FindFirstSet(mLibres);
			if (slot < 0) {
				return -1;
			}
			mLibres &= ~(1u << slot);
			return slot;
		}
		void Liberer(nk_int32 slot) {
			if (slot >= 0 && slot < MAX_SLOTS) {
				mLibres |= (1u << slot);
			}
		}
		nk_int32 CompterLibres() const { return NkBits::CountBits(mLibres); }
		bool EstLibre(nk_int32 slot) const { return (mLibres & (1u << slot)) != 0; }

	private:
		nk_uint32 mLibres; // bit i à 1 : slot i libre
};
// [/extrait]

// [extrait:reseau]
// Exemple 2 : en-tête réseau en big-endian. Les champs sont sérialisés octet par octet dans un tampon, sans memcpy
// ni structure compactée : l'ordre des octets est ainsi visible et ne dépend pas de la mise en page de la structure.
struct EnteteReseau {
	nk_uint16 magique;
	nk_uint16 version;
	nk_uint32 tailleCharge;
	nk_uint32 sommeControle;
};
static void Ecrire16(nk_uint8 *t, nk_uint16 v) {
	const nk_uint16 g = NkBits::ByteSwap16(v); // en little-endian : met l'octet fort d'abord
	t[0] = static_cast<nk_uint8>(g & 0xFF);
	t[1] = static_cast<nk_uint8>(g >> 8);
}
static void Ecrire32(nk_uint8 *t, nk_uint32 v) {
	const nk_uint32 g = NkBits::ByteSwap32(v);
	for (nk_int32 i = 0; i < 4; ++i) {
		t[i] = static_cast<nk_uint8>((g >> (8 * i)) & 0xFF);
	}
}
static nk_uint16 Lire16(const nk_uint8 *t) {
	return NkBits::ByteSwap16(static_cast<nk_uint16>(t[0] | (t[1] << 8)));
}
static nk_uint32 Lire32(const nk_uint8 *t) {
	nk_uint32 g = 0;
	for (nk_int32 i = 0; i < 4; ++i) {
		g |= static_cast<nk_uint32>(t[i]) << (8 * i);
	}
	return NkBits::ByteSwap32(g);
}
void Serialiser(const EnteteReseau &hote, nk_uint8 *tampon) {
	Ecrire16(tampon + 0, hote.magique);
	Ecrire16(tampon + 2, hote.version);
	Ecrire32(tampon + 4, hote.tailleCharge);
	Ecrire32(tampon + 8, hote.sommeControle);
}
bool Deserialiser(const nk_uint8 *tampon, EnteteReseau &hote) {
	hote.magique = Lire16(tampon + 0);
	if (hote.magique != 0xABCD) {
		return false; // paquet corrompu ou mauvais protocole
	}
	hote.version = Lire16(tampon + 2);
	hote.tailleCharge = Lire32(tampon + 4);
	hote.sommeControle = Lire32(tampon + 8);
	return true;
}
// [/extrait]

// [extrait:chiffrement]
// Exemple 3 : XOR et rotation. Un jouet pour montrer RotateLeft et RotateRight, PAS un vrai chiffrement.
class ChiffreSimple {
	public:
		explicit ChiffreSimple(nk_uint32 cle) : mCle(cle) {}
		nk_uint32 Chiffrer(nk_uint32 clair) const {
			nk_uint32 etat = clair ^ mCle;
			etat = NkBits::RotateLeft(etat, 7);
			etat ^= NkBits::RotateLeft(mCle, 3);
			return etat;
		}
		nk_uint32 Dechiffrer(nk_uint32 chiffre) const {
			nk_uint32 etat = chiffre;
			etat ^= NkBits::RotateLeft(mCle, 3);
			etat = NkBits::RotateRight(etat, 7); // inverse de RotateLeft
			return etat ^ mCle;
		}
		static nk_uint8 SommeDeControle(nk_uint32 donnees) { return static_cast<nk_uint8>(NkBits::CountBits(donnees) & 0xFF); }

	private:
		nk_uint32 mCle;
};
// [/extrait]

// [extrait:champs]
// Exemple 4 : extraire et insérer des champs de bits. Les mêmes nombres que dans le commentaire du fragment.
struct PaquetPerso {
	nk_uint8 flags; // bits 0 à 3 : version, bits 4 à 7 : options
	nk_uint8 type;
	nk_uint16 longueur;
	nk_uint8 Version() const { return NkBits::ExtractBits(flags, 0, 4); }
	void SetVersion(nk_uint8 v) { flags = NkBits::InsertBits(flags, v, 0, 4); }
	nk_uint8 Options() const { return NkBits::ExtractBits(flags, 4, 4); }
	void SetOptions(nk_uint8 o) { flags = NkBits::InsertBits(flags, o, 4, 4); }
};
// [/extrait]

// [extrait:alignement]
// Exemple 5 : un allocateur aligné sur une puissance de deux, dans un tampon fixe (malloc/free sont remplacés). Il
// faut de la place pour la taille arrondie ET pour l'alignement.
class AllocateurAligne {
	public:
		void *Allouer(nk_size taille, nk_size alignement) {
			if (!NkBits::IsPowerOfTwo(alignement)) {
				return nullptr;
			}
			const nk_size tailleArrondie = NkBits::NextPowerOfTwo(static_cast<nk_uint32>(taille));
			if (tailleArrondie + alignement > sizeof(mArene)) {
				return nullptr;
			}
			const uintptr brut = reinterpret_cast<uintptr>(mArene);
			const uintptr aligne = (brut + alignement - 1) & ~(static_cast<uintptr>(alignement) - 1);
			return reinterpret_cast<void *>(aligne);
		}

	private:
		alignas(64) nk_uint8 mArene[4096];
};
// [/extrait]

int main() {
	// [extrait:slots_usage]
	{
		GestionnaireSlots gestionnaire;
		const nk_int32 s1 = gestionnaire.Allouer();
		const nk_int32 s2 = gestionnaire.Allouer();
		NkPrintln("slots alloués : {} et {}", s1, s2);
		NkPrintln("libres : {}/{}", gestionnaire.CompterLibres(), GestionnaireSlots::MAX_SLOTS);
		gestionnaire.Liberer(s1);
		NkPrintln("slot 0 est {}", gestionnaire.EstLibre(0) ? "libre" : "occupé");
		// Contre-épreuve : quand tout est pris, FindFirstSet de 0 rend -1 et Allouer aussi.
		GestionnaireSlots plein;
		for (nk_int32 i = 0; i < GestionnaireSlots::MAX_SLOTS; ++i) {
			(void)plein.Allouer();
		}
		NkPrintln("après 32 allocations : prochain {}", plein.Allouer());
	}
	// [/extrait]

	// [extrait:reseau_usage]
	{
		EnteteReseau hote;
		hote.magique = 0xABCD;
		hote.version = 0x0002;
		hote.tailleCharge = 1024;
		hote.sommeControle = 0xDEADBEEF;
		nk_uint8 tampon[12];
		Serialiser(hote, tampon);
		NkPrintln("octets sur le fil : {:02X} {:02X} | {:02X} {:02X} | {:02X} {:02X} {:02X} {:02X}", tampon[0], tampon[1], tampon[2], tampon[3],
			tampon[4], tampon[5], tampon[6], tampon[7]);
		EnteteReseau recu;
		if (Deserialiser(tampon, recu)) {
			NkPrintln("reçu v{}, charge de {} octets, somme {:08X}", recu.version, recu.tailleCharge, recu.sommeControle);
		}
		tampon[0] = 0x00; // magique abîmé
		NkPrintln("paquet corrompu accepté : {}", Deserialiser(tampon, recu) ? "oui" : "non");
	}
	// [/extrait]

	// [extrait:chiffrement_usage]
	{
		ChiffreSimple chiffre(0x12345678);
		const nk_uint32 original = 0xDEADBEEF;
		const nk_uint32 chiffre1 = chiffre.Chiffrer(original);
		const nk_uint32 dechiffre = chiffre.Dechiffrer(chiffre1);
		NkPrintln("Original  : 0x{:08X}", original);
		NkPrintln("Chiffré   : 0x{:08X}", chiffre1);
		NkPrintln("Déchiffré : 0x{:08X}", dechiffre);
		NkPrintln("Somme de contrôle : 0x{:02X} ({} bits à 1)", ChiffreSimple::SommeDeControle(original), NkBits::CountBits(original));
		ChiffreSimple mauvaise(0x11111111);
		NkPrintln("mauvaise clé retrouve l'original : {}", mauvaise.Dechiffrer(chiffre1) == original ? "oui" : "non");
	}
	// [/extrait]

	// [extrait:champs_usage]
	{
		PaquetPerso paquet;
		paquet.flags = 0;
		paquet.SetVersion(3);
		paquet.SetOptions(0b1010);
		paquet.type = 7;
		paquet.longueur = 256;
		NkPrintln("octet de drapeaux : 0x{:02X}", paquet.flags);
		nk_int32 binaire = 0;
		for (nk_int32 i = 7; i >= 0; --i) {
			binaire = binaire * 10 + ((paquet.flags >> i) & 1);
		}
		NkPrintln("en binaire : {:08}", binaire);
		const nk_uint8 recu = 0xE5; // 11100101
		NkPrintln("analysé : version {}, options {}", NkBits::ExtractBits(recu, 0, 4), NkBits::ExtractBits(recu, 4, 4));
	}
	// [/extrait]

	// [extrait:alignement_usage]
	{
		AllocateurAligne allocateur;
		void *tampon = allocateur.Allouer(1000, 64);
		if (tampon) {
			NkPrintln("alloué, aligné sur 64 octets : {}", (reinterpret_cast<uintptr>(tampon) % 64) == 0 ? "oui" : "non");
		}
		NkPrintln("alignement 48 (pas une puissance de deux) : {}", allocateur.Allouer(100, 48) ? "accepté" : "refusé");
		NkPrintln("demande trop grande : {}", allocateur.Allouer(5000, 64) ? "acceptée" : "refusée");
		NkPrintln("NextPowerOfTwo(1000) = {}", NkBits::NextPowerOfTwo(static_cast<nk_uint32>(1000)));
	}
	// [/extrait]
	return 0;
}
