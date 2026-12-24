# Tables par module

AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Une table par module quand plusieurs agents travaillent en parallèle, chacun dans sa branche : `rename_<Module>.tsv`
(noms du code, même en-tête que `../rename_table.tsv`) et `files_<Module>.tsv` (noms de fichiers, même en-tête que
`../file_table.tsv`). On les passe par `--table` à `nk_rename.py` et `nk_rename_files.py`, par `--renames` et
`--file-table` aux bancs. Chaque branche ajoute ses propres fichiers : les fusions ne se disputent aucune ligne.
