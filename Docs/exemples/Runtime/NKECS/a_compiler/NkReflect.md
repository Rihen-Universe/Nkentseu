<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkReflect.h

Déplacés le 24/12/2026 depuis `Kernel/Runtime/NKECS/src/NKECS/Reflect/NkReflect.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage (certains noms ont changé
depuis). Les exemples compilés du module sont dans `Docs/exemples/Runtime/NKECS/`.

**Compilés le 26/12/2026** : `Docs/exemples/Runtime/NKECS/ecs_reflexion.cpp` (sortie dans `ecs_reflexion.attendu`, zéro
avertissement en `-Wall -Wextra`, trois courses identiques, avec contre-épreuves : nom inconnu, lecture seule limitée à
`level`). Corrections de la page d'après le vrai code : `NK_REFLECT_END` prend le type (`NK_REFLECT_END(PlayerStats)`) ;
`NK_FIELD_META` ne renseigne pas `displayName` (il reste nul, on affiche alors `name`) ; les bornes sont des `float32`
(`1.f, 100.f`) ; `NkIdOf` s'écrit `ecs::NkIdOf` : avec `using namespace nkentseu;` ET `using namespace nkentseu::ecs;`
ensemble l'appel est ambigu (alias du namespace `nkentseu` et fonction d'`ecs`) ; `printf` est remplacé par `NkPrintln`.

## Lignes 515 à 605 de l'en-tête

```cpp
// =============================================================================
// EXEMPLES D'UTILISATION DE NKREFLECT.H
// =============================================================================

/*
// -----------------------------------------------------------------------------
// Exemple 1 : Déclaration simple d'un composant réflexif
// -----------------------------------------------------------------------------
struct PlayerStats {
	float32 health = 100.f;
	float32 mana = 50.f;
	int32   level = 1;
};

NK_COMPONENT(PlayerStats)

NK_REFLECT_BEGIN(PlayerStats)
	NK_FIELD_META(health,
				  NK_MetaFlag_Range | NK_MetaFlag_Edit_Anywhere | NK_MetaFlag_Serialize,
				  "Stats", "Points de vie du joueur", 0.f, 1000.f)
	NK_FIELD_META(mana,
				  NK_MetaFlag_Range | NK_MetaFlag_Edit_Anywhere | NK_MetaFlag_Serialize,
				  "Stats", "Points de mana du joueur", 0.f, 500.f)
	NK_FIELD_META(level,
				  NK_MetaFlag_Edit_Defaults_Only | NK_MetaFlag_Read_Only,
				  "Stats", "Niveau du personnage (lecture seule)", 1, 100)
NK_REFLECT_END()

// -----------------------------------------------------------------------------
// Exemple 2 : Utilisation du registre pour introspection
// -----------------------------------------------------------------------------
void Exemple_Introspection() {
	using namespace nkentseu::ecs::reflect;

	const NkTypeInfo* info = NkReflectRegistry::Global().Get(NkIdOf<PlayerStats>());
	if (info) {
		printf("Type: %s, Size: %u bytes, Fields: %u\n",
			   info->name, info->size, info->fieldCount);

		for (uint32 i = 0; i < info->fieldCount; ++i) {
			const NkFieldInfo& field = info->fields[i];
			printf("  - %s: offset=%u, size=%u, flags=0x%llx\n",
				   field.name, field.offset, field.size, field.metaFlags);

			if (field.HasFlag(NK_MetaFlag_Range)) {
				printf("    Range: [%.1f, %.1f]\n", field.minValue, field.maxValue);
			}
		}
	}
}

// -----------------------------------------------------------------------------
// Exemple 3 : Accès aux métadonnées pour générer une UI d'éditeur
// -----------------------------------------------------------------------------
void Exemple_EditeurUI() {
	using namespace nkentseu::ecs::reflect;

	const NkTypeInfo* info = NkReflectRegistry::Global().GetByName("PlayerStats");
	if (!info) return;

	for (uint32 i = 0; i < info->fieldCount; ++i) {
		const NkFieldInfo& field = info->fields[i];

		// Ignorer les champs cachés
		if (field.HasFlag(NK_MetaFlag_Hide_In_Editor)) {
			continue;
		}

		// Afficher la catégorie
		if (NkSameNames(field.category, "Stats")) {
			printf("=== %s ===\n", field.category);
		}

		// Afficher le champ avec tooltip
		printf("%s", field.displayName ? field.displayName : field.name);
		if (field.tooltip) {
			printf(" [? %s]", field.tooltip);
		}
		printf("\n");

		// Afficher un slider si c'est un range
		if (field.HasFlag(NK_MetaFlag_Range)) {
			printf("  Slider: %.1f -> %.1f\n", field.minValue, field.maxValue);
		}

		// Afficher comme readonly si nécessaire
		if (field.HasFlag(NK_MetaFlag_Read_Only)) {
			printf("  [Lecture seule]\n");
		}
	}
}
*/
```
