---
classe: NkXrPose
---
# NkXrPose

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen -->

## Résumé

Une position et une orientation exprimées dans un espace de base, avec leur composition, leur inverse et leurs matrices.

## Description

La pose XR : position + orientation (quaternion unitaire), horodatée, et son outillage, matrices monde/vue, composition, vitesses, extrapolation.

### Caractéristiques

- Une pose LOCALISE une entité dans un espace de base : p_espace = orientation * p_entité + position (rotation PUIS translation, la convention XrPosef). La matrice de VUE est donc l'INVERSE de la pose de l'œil, écrite ici une seule fois pour que personne ne la re-dérive.
- Prédiction par extrapolation à vitesses constantes (linéaire + angulaire). C'est le modèle honnête d'un étage 0 : les vrais runtimes filtrent l'IMU en plus, mais l'API, « donne-moi la pose à l'instant T futur », est déjà la bonne, et c'est elle qui structure l'appelant.

### Algorithmes implémentés

- Vitesse angulaire depuis deux quaternions horodatés (log du delta, via axe-angle) et intégration inverse (exp) pour extrapoler.
