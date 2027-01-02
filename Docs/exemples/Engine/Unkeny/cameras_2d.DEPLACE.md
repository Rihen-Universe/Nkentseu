# cameras_2d.cpp a été déplacé

Le 02/12/2026 (unkeny-suite-6, sur la règle de unkeny-scenes-8) : l'exemple `cameras_2d.cpp` et son
`cameras_2d.expected` vivent dans le dépôt d'Unkeny, `Engine/Unkeny/examples/`.

La raison : Unkeny est un dépôt PRIVÉ ; la construction publique de la documentation ne peut pas le lire. Les exemples
qui touchent Unkeny sont donc compilés et vérifiés par le dépôt d'Unkeny lui-même
(`Engine/Unkeny/examples/NkUnkenyExamples.jenga`, avec `NK_UNKENY_EXEMPLES=1`, puis
`bash Engine/Unkeny/examples/bench_examples.sh` depuis la racine Nkentseu).
