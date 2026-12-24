---
classe: NkWebSocketHost
---
# NkWebSocketHost

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Un serveur WebSocket qui accepte plusieurs clients et que tu fais avancer à la main.

## Description

`NkWebSocketHost` écoute sur un port, accepte des clients, lit leurs messages et leur répond. Il ne crée aucun fil
d'exécution : tout se passe dans `PollAt`, que tu appelles à chaque tour de ta boucle avec l'heure courante en
millisecondes. Il n'attend jamais, ni un client lent, ni une connexion qui s'ouvre.

Les messages et les connexions te reviennent sous forme d'événements, que tu lis avec `NextEvent`. Un client est
désigné par un numéro (`event.client`) qui n'est jamais zéro et jamais réutilisé.

Avant `Start`, tu peux exiger un en-tête de la requête d'ouverture (`RequireHeader`), n'accepter qu'une origine
(`AllowOrigin`) ou un sous-protocole (`AcceptProtocol`). Un client qui ne les respecte pas est refusé, et le compteur
de refus (`Refusals`, `RefusalCount`) le garde.

## Membres

### `Start`

Ouvre l'écoute, sur un port (`0` laisse le système choisir un port libre, que `Port` rend ensuite) ou sur une
adresse. Rend vrai si l'écoute est ouverte. Les bornes (`NkWebSocketLimits`) fixent le nombre de clients, la taille
des messages et les débits.

### `PollAt`

Accepte, lit, écrit et ferme ce qui doit l'être. L'heure est celle que tu donnes : un banc peut la faire avancer sans
attendre, et une machine chargée ne change rien au résultat.

### `NextEvent`

Retire l'événement le plus ancien. Un message reçu est du contenu venu d'ailleurs : ne le crois pas et ne le recopie
pas dans un journal.

### `Stop`

Prévient chaque client (code 1001), laisse `waitMs` millisecondes au plus pour sa réponse, puis ferme tout.

## Voir aussi

Exemple compilé : `Docs/exemples/System/NKNetwork/echo_local.cpp`.
