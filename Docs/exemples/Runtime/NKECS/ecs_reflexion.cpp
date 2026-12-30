/**
 * @file ecs_reflexion.cpp
 * @brief Exemples compilés de la page a_compiler/NkReflect.md : déclarer un composant réflexif (NK_COMPONENT,
 *        NK_REFLECT_BEGIN/END, NK_FIELD_META), le relire par le registre (Get, GetByName) et en tirer ce qu'un éditeur
 *        affiche. Sortie comparée à ecs_reflexion.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKECS/NKECS.h"
#include "NKECS/Reflect/NkReflect.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
// Pas de «using namespace» sur nkentseu ET nkentseu::ecs ensemble : NkIdOf serait ambigu (voir la page).
using namespace nkentseu::ecs::reflect;

// ── Exemple 1 : déclaration d'un composant réflexif ──
struct PlayerStats {
	float32 health = 100.f;
	float32 mana = 50.f;
	int32 level = 1;
};

NK_COMPONENT(PlayerStats)

NK_REFLECT_BEGIN(PlayerStats)
	NK_FIELD_META(health, NK_MetaFlag_Range | NK_MetaFlag_Edit_Anywhere | NK_MetaFlag_Serialize, "Stats",
				  "Points de vie du joueur", 0.f, 1000.f)
	NK_FIELD_META(mana, NK_MetaFlag_Range | NK_MetaFlag_Edit_Anywhere | NK_MetaFlag_Serialize, "Stats",
				  "Points de mana du joueur", 0.f, 500.f)
	NK_FIELD_META(level, NK_MetaFlag_Edit_Defaults_Only | NK_MetaFlag_Read_Only, "Stats",
				  "Niveau du personnage (lecture seule)", 1.f, 100.f)
NK_REFLECT_END(PlayerStats)

int main() {
	// ── Exemple 2 : l'introspection par le registre ──
	const NkTypeInfo *info = NkReflectRegistry::Global().Get(ecs::NkIdOf<PlayerStats>());
	if (info == nullptr) {
		NkPrintln("PlayerStats absent du registre de réflexion");
		return 1;
	}
	NkPrintln("Type : {}, taille : {} octets, champs : {}", info->name, info->size, info->fieldCount);
	for (uint32 i = 0; i < info->fieldCount; ++i) {
		const NkFieldInfo &champ = info->fields[i];
		NkPrintln("  - {} : décalage {}, taille {}", champ.name, champ.offset, champ.size);
		if (champ.HasFlag(NK_MetaFlag_Range)) {
			NkPrintln("    plage : de {} à {}", champ.minValue, champ.maxValue);
		}
	}

	// ── Exemple 3 : ce qu'un éditeur affiche, retrouvé par le nom ──
	const NkTypeInfo *parNom = NkReflectRegistry::Global().GetByName("PlayerStats");
	NkPrintln("même description par le nom : {}", parNom == info ? "oui" : "non");
	for (uint32 i = 0; i < parNom->fieldCount; ++i) {
		const NkFieldInfo &champ = parNom->fields[i];
		if (champ.HasFlag(NK_MetaFlag_Hide_In_Editor)) {
			continue;
		}
		if (NkSameNames(champ.category, "Stats")) {
			NkPrintln("[{}] {} ({})", champ.category, champ.displayName != nullptr ? champ.displayName : champ.name,
					  champ.tooltip);
		}
		if (champ.HasFlag(NK_MetaFlag_Read_Only)) {
			NkPrintln("  lecture seule");
		}
	}

	// Contre-épreuves : un nom inconnu, et la lecture seule qui ne touche que `level`.
	NkPrintln("type inconnu trouvé : {}", NkReflectRegistry::Global().GetByName("Inconnu") != nullptr ? "oui" : "non");
	NkPrintln("health en lecture seule : {}", info->fields[0].HasFlag(NK_MetaFlag_Read_Only) ? "oui" : "non");
	NkPrintln("level en lecture seule : {}", info->fields[2].HasFlag(NK_MetaFlag_Read_Only) ? "oui" : "non");
	return 0;
}
