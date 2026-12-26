# Tables à appliquer

AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Ce dossier garde les tables de renommage qui NE SONT PAS ENCORE APPLIQUÉES au code. Ni le guide de migration
(`nk_migration_guide.py`), ni l'en-tête de compatibilité (`nk_compat_header.py`), ni `nk_migrate.py` ne le lisent :
ils ne lisent que `tables/rename_*.tsv`, sans descendre dans les sous-dossiers. Une table rangée ici n'annonce donc
aucun renommage qui n'existe pas.

## rename_NKEvent_enum.tsv : table NON appliquée

Les valeurs d'énumération de NKEvent à la convention `NK_<Type sans Nk>_<Mots>` (CONVENTIONS_CODE.md § 5.1), tirées
par `nk_enum_values.py` : 660 valeurs. Le code ne les porte pas encore : `NkDropEvent.h` écrit toujours
`NK_DROP_TYPE_UNKNOWN`, et non `NK_DropType_Unknown`.

Voir la passe des noms de NKEvent : seconde passe de `nk_rename` sur NKEvent et ses appelants, avec cette table. Les
229 valeurs écrites dans une chaîne du module gardent leur ancien nom dans la chaîne, comme la lecture l'exige (la
colonne « note » le dit). Ensuite seulement, la table passe dans `tables/`, commitée avec le code renommé, puis le
guide et `NkLegacyNames.h` se régénèrent.
