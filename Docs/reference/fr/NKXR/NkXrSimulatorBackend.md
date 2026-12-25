---
classe: NkXrSimulatorBackend
---
# NkXrSimulatorBackend

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen -->

## Résumé

Un casque simulé sur ordinateur : la souris tourne la tête, le clavier déplace, aucun matériel n'est requis.

## Description

Le backend n°1 de NKXR : un casque SIMULÉ sur desktop. Souris = tête (delta brut, sans accélération OS), ZQSD/WASD = déplacement, stéréo côte à côte à charge de l'application. Aucun matériel requis : c'est lui qui force la bonne abstraction et c'est sur lui que tournent tous les tests.

### Caractéristiques

- Tête = yaw/pitch NON bornés par NkAngle (stockés en radians bruts : le wrap (-180,180] de NkAngle casserait un yaw cumulé) ; pitch clampé à ±89° AVANT construction des angles.
- Orientation construite par MATRICES (RotY * RotX) puis convertie en quaternion : l'ordre de composition matriciel est sans ambiguïté, contrairement au sens de lecture de l'operator* des quaternions.
- Tracking horodaté avec vitesses → la prédiction à predictedDisplayTime est RÉELLE (extrapolation), et une latence simulée peut être injectée pour vérifier qu'elle compense (NK_XR_SIM_LATENCY_MS).
- Pose scriptable par variable d'environnement pour les captures déterministes de la boucle d'agent (NK_XR_SIM_POSE).

### Crochets d'environnement (tous optionnels)

NK_XR_SIM_POSE="yaw,pitch,x,y,z"  pose FIGÉE (degrés, mètres), entrées ignorées NK_XR_SIM_LATENCY_MS=<f>          latence de tracking simulée (défaut 0) NK_XR_SIM_HZ=<f>                  cadence d'affichage simulée (défaut 72) NK_XR_SIM_FOV="l,r,u,d"           FOV œil GAUCHE en degrés signés (défaut : symétrique, dérivé de l'aspect fenêtre) NK_XR_SIM_IPD=<f>                 écart interpupillaire en mètres NK_XR_SIM_EYE_HEIGHT=<f>          hauteur des yeux au départ (défaut 1,70 m) NK_XR_SIM_SPEED=<f>               vitesse de déplacement m/s (défaut 2,5)
