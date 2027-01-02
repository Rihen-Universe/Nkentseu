# projection_2_5d.cpp a été déplacé

Le 02/12/2026 (unkeny-scenes-9, arbitrage du coordinateur) : l'exemple `projection_2_5d.cpp` et son
`projection_2_5d.expected` vivent maintenant dans le dépôt d'Unkeny, `Engine/Unkeny/examples/`.

La raison : Unkeny, Noge et NKBlueprint sont des dépôts PRIVÉS ; la construction publique de la documentation ne peut
pas les lire. Les exemples qui touchent Unkeny sont donc compilés et vérifiés par le dépôt d'Unkeny lui-même
(`Engine/Unkeny/examples/NkUnkenyExamples.jenga`, avec `NK_UNKENY_EXEMPLES=1`, puis
`bash Engine/Unkeny/examples/bench_examples.sh` depuis la racine Nkentseu).
