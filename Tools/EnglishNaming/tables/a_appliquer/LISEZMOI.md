# Tables à appliquer

AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Ce dossier garde les tables de renommage qui NE SONT PAS ENCORE APPLIQUÉES au code. Ni le guide de migration
(`nk_migration_guide.py`), ni l'en-tête de compatibilité (`nk_compat_header.py`), ni `nk_migrate.py` ne le lisent :
ils ne lisent que `tables/rename_*.tsv`, sans descendre dans les sous-dossiers. Une table rangée ici n'annonce donc
aucun renommage qui n'existe pas.

Aucune table n'est en attente (rename_NKEvent_enum.tsv a été appliquée le 27/12/2026 et se trouve dans tables/).
