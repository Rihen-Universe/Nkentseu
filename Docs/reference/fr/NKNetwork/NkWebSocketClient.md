---
classe: NkWebSocketClient
---
# NkWebSocketClient

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Un client WebSocket pour un jeu ou un outil, que tu fais avancer à la main.

## Description

`NkWebSocketClient` se connecte à un serveur WebSocket (RFC 6455) comme [[NkWebSocketHost]], sans fil d'exécution
ni attente. `Connect` part et rend la main tout de suite ; la suite arrive par des événements, que tu lis avec
`NextEvent` après avoir appelé `Poll` (ou `PollAt` avec une heure en millisecondes) à chaque tour de boucle.

Un serveur absent n'est pas une erreur de `Connect` : tu reçois un événement de fermeture avec sa raison, que
`LastError` rend aussi. Avec `options.tls`, la connexion est chiffrée (`wss://`) : Schannel sous Windows, mbed-TLS
ailleurs si NKNetwork est construit avec `NK_ENABLE_TLS=1`.

## Membres

### `Connect`

Coupe la connexion précédente s'il y en a une, puis lance la nouvelle vers une adresse. Rend faux si l'adresse ou les
options sont mal écrites (`LastError` dit pourquoi) ; le reste se lit dans les événements.

### `NextEvent`

Retire l'événement le plus ancien : ouverture (tu peux envoyer), message (dans `data`) ou fermeture (`code`, `reason`).

### `SendText`, `SendBinary`

Mettent un message en file d'envoi ; `SendQueueBytes` dit ce qui n'est pas encore parti.

### `Close`

Envoie l'adieu avec un code et une phrase ; la réponse du serveur est attendue par `Poll`.

## Voir aussi

Exemple compilé : `Docs/exemples/System/NKNetwork/echo_local.cpp`.
