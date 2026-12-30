# NKNetwork : le réseau de Nkentseu

## En bref (24/12/2026)

**Rôle.** Parler à d'autres machines sans bibliothèque réseau externe, en six étages qui se superposent :
- **Core** : adresses, résultats (`NkNetResult`), ordre des octets (`NkHToN32`...), choix de la carte réseau, hasard ;
- **Transport** : `NkSocket` (TCP et UDP), `NkReliableUDP` (fiable par-dessus l'UDP), `NkTlsClient` (TLS : Schannel sous
  Windows, mbed-TLS ailleurs), `NkWebSocketClient`, `NkWebSocketHost` (plusieurs clients) et `NkWebSocketServer` (un seul client) ;
- **Protocol** : `NkBitWriter`/`NkBitReader` (flux de bits) et `NkConnection` (connexion, compteurs, pertes) ;
- **HTTP** : `NkHTTPClient` ; **RPC** : appels distants ; **Lobby** : sessions, salons, appariement ;
- **Replication** : `NkNetWorld`, les entités et leurs instantanés pour un jeu en ligne.

**Dépendances.** `NKCore`, `NKPlatform`, `NKMemory`, `NKContainers`, `NKLogger`, `NKThreading`, `NKMath`, `NKTime`,
`NKFileSystem` (déclarées dans `NKNetwork.jenga`), et `NKMbedTLS` quand le TLS par mbed-TLS est demandé. Sous Windows :
`ws2_32`, `secur32`, `crypt32`. Construction par Jenga depuis la racine.

**Règle de la boucle.** Rien n'attend : `Connect`, `Start` et `Poll` rendent la main tout de suite. On appelle `Poll`
(ou `PollAt` avec une heure en millisecondes, pour les bancs) à chaque tour, puis on lit les événements.

**Exemple** : `Docs/exemples/System/NKNetwork/echo_local.cpp`, un serveur et un client WebSocket sur 127.0.0.1, compilé,
lié et exécuté (sa sortie est comparée à `echo_local.attendu`).

```cpp
NkWebSocketHost host;
host.Start(static_cast<uint16>(0));                 // le système choisit un port libre
NkWebSocketClient client;
client.Connect(NkAddress::Loopback(host.Port()));

for (uint64 now = 5u; ...; now += 5u) {
    host.PollAt(now);
    client.PollAt(now);
    NkWebSocketEvent event;
    while (client.NextEvent(event)) { /* Opened : envoyer ; Message : lire event.data */ }
    while (host.NextEvent(event))   { /* Message : host.SendText(event.client, event.data) */ }
}
```

**Réglages.** Le TLS par mbed-TLS se demande à la construction (`NK_ENABLE_TLS=1`) ; sans lui, `wss://` ne marche que
sous Windows. Les bancs du module n'ouvrent que 127.0.0.1.

**Sous-protocole (30/12/2026).** Un `NkWebSocketHost` qui a reçu `AcceptProtocol("nom")` refuse par « 400 » le client
qui DEMANDE des sous-protocoles dont aucun n'est « nom » (raison comptée : `NK_WebSocketRefusal_Protocol`). Un client
qui n'en demande aucun reste admis, comme une liste qui contient « nom ». Avant, l'ouverture réussissait sans que le
serveur confirme un sous-protocole. Témoin : `H16_OriginAndToken` ; contre-épreuve : « sous-protocole » dans
`tests/tools/websocket_counter_checks.py`.

**Le long** : `ROADMAP.md` (l'ordre des étages) ; la documentation de chaque symbole est dans les en-têtes
(`@brief`, `@param`, `@return`).
