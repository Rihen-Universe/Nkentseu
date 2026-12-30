/**
 * @file enumeration.cpp
 * @brief Exemple de la documentation (NKCore) : NkEnumeration, d'après les fragments de NkEnumeration.h (a_compiler/NkEnumeration.md)
 *        rendus compilables : wrapper avec ToString() écrit à la main, drapeaux, macro de définition rapide, lecture et écriture
 *        du texte d'une énumération.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à enumeration.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCore/NkEnumeration.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

// [extrait:simple]
// Exemple 1 : un wrapper avec un ToString() écrit à la main. ToString() rend un NkEnumText (tampon fixe, sans bibliothèque
// standard) : on l'affiche avec CStr().
enum class EtatConnexion : nk_uint8 { Deconnecte = 0, Connexion = 1, Connecte = 2, Erreur = 3 };

class EtatConnexionEnum : public NkEnumeration<EtatConnexion, nk_uint8> {
	public:
		using NkEnumeration::NkEnumeration;

		NkEnumText ToString() const override {
			switch (static_cast<EtatConnexion>(value)) {
				case EtatConnexion::Deconnecte: return "Deconnecte";
				case EtatConnexion::Connexion: return "Connexion";
				case EtatConnexion::Connecte: return "Connecte";
				case EtatConnexion::Erreur: return "Erreur";
				default: return "Inconnu";
			}
		}
};

void AfficherEtat() {
	EtatConnexionEnum etat(EtatConnexion::Connecte);
	NkPrintln("Etat : {}", etat.ToString().CStr());
	const nk_uint8 brut = etat; // conversion implicite vers le type sous-jacent
	NkPrintln("valeur brute : {}", static_cast<nk_int32>(brut));
	if (etat == EtatConnexion::Connecte) {
		NkPrintln("connexion établie");
	}
	EtatConnexionEnum hors(static_cast<nk_uint8>(9));
	NkPrintln("hors liste : {}", hors.ToString().CStr());
}
// [/extrait]

// [extrait:drapeaux]
// Exemple 2 : des drapeaux. Les opérateurs bitwise de la base sont en commentaire : on active |= dans le wrapper. L'opérateur |
// entre DEUX valeurs d'une enum class n'existe pas : on part du wrapper. NK_ENUM_TO_STRING_ADD_CONTENT(Permission::Read) écrirait
// « Permission::Read » : on utilise ADD_CONTENT2(Read), qui ajoute le nom seul. Les noms sont mis bout à bout, sans séparateur.
enum class Permission : nk_uint8 { Aucune = 0, Lire = 1, Ecrire = 2, Executer = 4, Tout = 7 };

class PermissionEnum : public NkEnumeration<Permission, nk_uint8> {
	public:
		using NkEnumeration::NkEnumeration;
		using Enum = Permission; // les macros ...CONTENT2 écrivent Enum::Nom

		// Les opérateurs bitwise de la base sont en commentaire : on active ici celui dont on a besoin.
		PermissionEnum &operator|=(Permission p) noexcept {
			value |= static_cast<BASE_TYPE>(p);
			return *this;
		}

		// NK_ENUM_TO_STRING_BEGIN ouvre la fonction (virtual NkEnumText ToString() const override {) et NK_ENUM_TO_STRING_END la ferme.
		NK_ENUM_TO_STRING_BEGIN
		NK_ENUM_TO_STRING_ADD_CONTENT2(Lire)
		NK_ENUM_TO_STRING_ADD_CONTENT2(Ecrire)
		NK_ENUM_TO_STRING_ADD_CONTENT2(Executer)
		if (value == 0) {
			return "Aucune";
		}
		NK_ENUM_TO_STRING_END(Inconnu)
};

void GererPermissions() {
	PermissionEnum utilisateur(Permission::Lire);
	utilisateur |= Permission::Ecrire;
	if (utilisateur.HasFlag(Permission::Lire)) {
		NkPrintln("l'utilisateur peut lire");
	}
	NkPrintln("permissions : {}", utilisateur.ToString().CStr());
	utilisateur |= Permission::Executer;
	NkPrintln("permissions : {}", utilisateur.ToString().CStr());
	if (utilisateur == Permission::Tout) {
		NkPrintln("l'utilisateur a tous les droits");
	}
	NkPrintln("aucune : {}", PermissionEnum().ToString().CStr());
}
// [/extrait]

// [extrait:macro]
// Exemple 3 : la macro NkEnumeration() génère l'enum class (EnumNiveau), le wrapper (Niveau), les comparaisons, les opérateurs
// bitwise et HasFlag. Le troisième argument est le ToString() (SET_CONTENT2 : valeur exacte), le quatrième des méthodes en plus
// (vide ici). L'enum class s'appelle EnumNiveau (préfixe Enum) et le wrapper Niveau ; le wrapper n'a pas de comparaison d'ordre (<, >=) : on compare par ==. Le wrapper généré n'a pas de classe de base : ToString() n'y est pas virtuelle.
NkEnumeration(
	Niveau, nk_uint8,
	NK_ENUM_TO_STRING_BEGIN
		NK_ENUM_TO_STRING_SET_CONTENT2(Debug)
		NK_ENUM_TO_STRING_SET_CONTENT2(Info)
		NK_ENUM_TO_STRING_SET_CONTENT2(Avertissement)
		NK_ENUM_TO_STRING_SET_CONTENT2(Erreur)
	NK_ENUM_TO_STRING_END(Inconnu),
	,
	Debug = 0, Info = 1, Avertissement = 2, Erreur = 3
);

void JournaliserNiveau(Niveau niveau, const char *message) {
	NkPrintln("[{}] {}", niveau.ToString().CStr(), message);
	if (niveau == EnumNiveau::Avertissement || niveau == EnumNiveau::Erreur) {
		NkPrintln("  -> à traiter en priorité");
	}
}
// [/extrait]

// [extrait:texte]
// Exemple 4 : relire une énumération depuis son texte. Les macros NK_STRING_TO_ENUM_* sont expérimentales : on écrit ici un
// analyseur manuel avec NkEnumText::Egal (comparaison de textes C, sans bibliothèque standard), plus sûr que la recherche de
// sous-chaîne des macros ADD_CONTENT.
enum class ModeRendu : nk_uint8 { Logiciel = 0, OpenGL = 1, Vulkan = 2, DirectX12 = 3, Metal = 4 };

class ModeRenduEnum : public NkEnumeration<ModeRendu, nk_uint8> {
	public:
		using NkEnumeration::NkEnumeration;
		using Enum = ModeRendu;

		NK_ENUM_TO_STRING_BEGIN
		NK_ENUM_TO_STRING_SET_CONTENT2(Logiciel)
		NK_ENUM_TO_STRING_SET_CONTENT2(OpenGL)
		NK_ENUM_TO_STRING_SET_CONTENT2(Vulkan)
		NK_ENUM_TO_STRING_SET_CONTENT2(DirectX12)
		NK_ENUM_TO_STRING_SET_CONTENT2(Metal)
		NK_ENUM_TO_STRING_END(Inconnu)

		static ModeRenduEnum Depuis(const char *texte) {
			static const struct { const char *nom; ModeRendu mode; } table[] = {
				{"Logiciel", ModeRendu::Logiciel}, {"OpenGL", ModeRendu::OpenGL}, {"Vulkan", ModeRendu::Vulkan},
				{"DirectX12", ModeRendu::DirectX12}, {"Metal", ModeRendu::Metal}};
			for (const auto &entree : table) {
				if (NkEnumText::Egal(texte, entree.nom)) {
					return ModeRenduEnum(entree.mode);
				}
			}
			return ModeRenduEnum(ModeRendu::Logiciel); // repli
		}
};

void RelireModes() {
	NkPrintln("Vulkan -> {}", ModeRenduEnum::Depuis("Vulkan").ToString().CStr());
	NkPrintln("Metal -> {}", ModeRenduEnum::Depuis("Metal").ToString().CStr());
	NkPrintln("inconnu -> {}", ModeRenduEnum::Depuis("Glide").ToString().CStr());
	NkPrintln("aller-retour : {}", ModeRenduEnum::Depuis(ModeRenduEnum(ModeRendu::DirectX12).ToString().CStr()) == ModeRendu::DirectX12 ? "oui" : "non");
}
// [/extrait]

int main() {
	AfficherEtat();
	GererPermissions();
	JournaliserNiveau(EnumNiveau::Info, "application démarrée");
	JournaliserNiveau(EnumNiveau::Erreur, "disque plein");
	RelireModes();
	return 0;
}
