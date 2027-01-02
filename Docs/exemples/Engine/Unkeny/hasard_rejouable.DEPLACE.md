# replayable_random.cpp a été déplacé

Le 02/12/2026 (unkeny-scenes-8, arbitrage du coordinateur) : l'exemple `replayable_random.cpp` et son
`replayable_random.expected` vivent maintenant dans le dépôt d'Unkeny, `Engine/Unkeny/examples/`.

La raison : Unkeny, Noge et NKBlueprint sont des dépôts PRIVÉS ; la construction publique de la documentation ne peut
pas les lire. Les exemples qui touchent Unkeny sont donc compilés et vérifiés par le dépôt d'Unkeny lui-même
(`Engine/Unkeny/examples/NkUnkenyExamples.jenga`, avec `NK_UNKENY_EXEMPLES=1`).
