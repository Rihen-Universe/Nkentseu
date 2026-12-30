/**
 * @file inspecteur_et_enums.cpp
 * @brief Exemple de la documentation (NKReflection) : l'inspecteur (lister et modifier les propriétés par leur nom) et les énumérations.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à inspecteur_et_enums.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKReflection/NkReflection.h"
#include "NKReflection/NkReflectVariant.h"
#include "NKReflection/NkReflectMeta.h"
#include "NKReflection/NkInspector.h"
#include "NKReflection/NkEnumDescriptor.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::reflection;

// [extrait:classe]
// NKENTSEU_PROPERTY_FLAGS déclare le membre ET le rend visible, avec des drapeaux d'édition.
NKENTSEU_DISABLE_WARNING_PUSH
NKENTSEU_DISABLE_WARNING_CLANG("-Winvalid-offsetof")
class Reglages {
		NKENTSEU_REFLECT_CLASS(Reglages)
	public:
		NKENTSEU_PROPERTY_FLAGS(nk_float32, volume, NK_REFLECT_RANGE)
	public:
		NKENTSEU_PROPERTY(nk_bool, pleinEcran)
	public:
		NKENTSEU_PROPERTY_FLAGS(nk_int32, version, NK_REFLECT_READONLY)
	public:
		NKENTSEU_PROPERTY_FLAGS(nk_int32, jeton, NK_REFLECT_HIDE_EDITOR)
};
NKENTSEU_DISABLE_WARNING_POP

// Une énumération : à placer dans un fichier .cpp, avec la liste de ses valeurs.
enum class Qualite : nk_uint8 { Basse = 0, Moyenne = 1, Haute = 2 };
NKENTSEU_REFLECT_ENUM(Qualite, Basse, Moyenne, Haute)
// [/extrait]

int main() {
	Reglages r;
	r.volume = 0.5f;
	r.pleinEcran = true;
	r.version = 3;
	r.jeton = 777;

	// [extrait:details]
	// Les détails d'affichage d'une propriété : plage, aide, nom lisible. On les pose sur la fiche.
	Reglages::GetvolumeProperty().SetRange(0.0f, 1.0f);
	Reglages::GetvolumeProperty().SetTooltip("Le niveau du son");
	Reglages::GetvolumeProperty().SetDisplayName("Volume sonore");
	// [/extrait]

	// [extrait:lister]
	// EnumerateEditableProperties donne, pour chaque propriété, ce dont un panneau d'édition a besoin.
	// Les propriétés cachées (NK_REFLECT_HIDE_EDITOR) ne sont pas listées.
	NkVector<NkEditableProperty> liste = EnumerateEditableProperties(r);
	NkPrintln("propriétés listées : {}", liste.Size());
	for (nk_usize i = 0; i < liste.Size(); ++i) {
		const NkEditableProperty& p = liste[i];
		NkPrintln("{} (affiché : {}) valeur : {}", p.name, p.displayName, p.value.ToString().CStr());
		if (p.hasRange) {
			NkPrintln("  plage : de {} à {}", p.rangeMin, p.rangeMax);
		}
		if (p.tooltip != nullptr) {
			NkPrintln("  aide : {}", p.tooltip);
		}
		if (p.readOnly) {
			NkPrintln("  lecture seule");
		}
	}
	// [/extrait]

	// [extrait:modifier]
	// On lit et on écrit par le nom. SetPropertyByName rend faux si la propriété est inconnue ou en lecture seule.
	NkPrintln("volume lu : {}", GetPropertyByName(r, "volume").ToFloat64());
	NkPrintln("écrire volume : {}", SetPropertyValue(r, "volume", 0.8f));
	NkPrintln("volume de l'objet : {}", r.volume);
	NkPrintln("écrire version (lecture seule) : {}", SetPropertyValue(r, "version", static_cast<nk_int32>(9)));
	NkPrintln("version de l'objet : {}", r.version);
	NkPrintln("écrire une propriété inconnue : {}", SetPropertyValue(r, "couleur", static_cast<nk_int32>(1)));
	NkPrintln("lire une propriété inconnue, valide : {}", GetPropertyByName(r, "couleur").IsValid());
	// [/extrait]

	// [extrait:enums]
	// Une énumération se convertit en nom et revient.
	NkPrintln("nom de Haute : {}", NkEnumToString(Qualite::Haute));
	Qualite lue = Qualite::Basse;
	NkPrintln("« Moyenne » trouvé : {}", NkEnumFromString("Moyenne", lue));
	NkPrintln("valeur lue : {}", static_cast<nk_int32>(lue));
	NkPrintln("« Ultra » trouvé : {}", NkEnumFromString("Ultra", lue));

	// Le descripteur donne la liste des valeurs.
	const NkEnumDescriptor* d = NkEnumRegistry::Get().FindFor<Qualite>();
	NkPrintln("valeurs : {}", d->GetCount());
	for (nk_usize i = 0; i < d->GetCount(); ++i) {
		NkPrintln("  {} = {}", d->GetEntryAt(i).name, d->GetEntryAt(i).value);
	}
	// [/extrait]

	return 0;
}
