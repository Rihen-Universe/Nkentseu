---
classe: NkArSession
---
# NkArSession

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen -->

## Résumé

Une image de caméra entre, des poses de marqueurs suivis et lissés en sortent, prêtes comme n'importe quelle pose XR.

## Description

La session AR : une image de caméra entre, des poses de marqueurs en sortent, prêtes à être consommées comme n'importe quelle pose XR. Elle tient ce que la détection seule ne peut pas tenir : la conversion en niveaux de gris, la CONTINUITÉ d'un marqueur d'une image à l'autre, et le lissage qui rend une pose regardable.

### Caractéristiques

- Pas de dépendance à NKCamera : l'application fournit les octets. Une webcam, un téléphone, un fichier ou une image de synthèse marchent donc à l'identique, c'est ce qui a permis de tout prouver sans caméra.
- Le suivi donne à chaque marqueur une VIE : apparu, suivi, perdu. Sans lui, un objet virtuel disparaîtrait à la première image ratée ; avec lui, il tient quelques images le temps que la détection revienne.
- Lissage exponentiel sur la position ET l'orientation (slerp) : une pose brute tremble, et le tremblement se voit bien plus qu'une petite erreur.
