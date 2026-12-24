---
classe: NkArImu
---
# NkArImu

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen -->

## Résumé

La rotation de l'appareil mesurée par ses capteurs plutôt que par l'image.

## Description

La centrale inertielle : mesurer la rotation de l'appareil par ses CAPTEURS plutôt que par l'image.

### Pourquoi ce fichier existe

Tout le travail fait sur `NkArFlow`, retrouver la rotation en comparant deux images, n'existe que parce qu'une webcam de bureau n'a pas de capteurs. Un téléphone, lui, porte un gyroscope : il donne la rotation directement, à deux cents mesures par seconde, sans avoir besoin de la moindre texture, et sans se laisser tromper par quelqu'un qui traverse le champ. Sur téléphone, mesurer vaut mieux que deviner.

### Ce que ce module apporte, et ce qu'il n'apporte pas

- il donne la ROTATION, et elle est excellente ;
- il ne donne PAS la translation. L'accéléromètre mesure une accélération, dont il faudrait intégrer deux fois le signal pour obtenir une position : le moindre biais devient alors des mètres d'erreur en quelques secondes. Marcher restera donc non suivi tant qu'il n'y aura pas de SLAM.
- il donne en revanche la VERTICALE (la pesanteur mesurée à l'arrêt), qui est un cadeau : elle donne gratuitement la normale du sol, dont la détection de plans aura besoin.
