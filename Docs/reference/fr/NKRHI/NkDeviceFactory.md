---
classe: NkDeviceFactory
---
# NkDeviceFactory

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Le point d'entrée de la couche RHI : elle crée le périphérique GPU d'une API donnée, ou le meilleur disponible, et
le détruit.

## Description

`NkDeviceFactory` n'a que des fonctions statiques. Elle reçoit un `NkDeviceInitInfo` (la fenêtre ou aucune, l'API,
la taille, les options) et rend un [[NkIDevice]], ou `nullptr` en cas d'échec. Un périphérique créé par la fabrique
se rend toujours par `Destroy`, qui l'arrête, le libère et remet ton pointeur à `nullptr`.

Trois façons de choisir l'API. `CreateForApi` prend celle que tu nommes : elle échoue si l'API n'est pas compilée
dans le binaire ou si la machine la refuse. `CreateWithFallback` essaie une liste dans ton ordre et garde la
première qui marche. `CreateAutoDetect` suit l'ordre le meilleur pour la plateforme et écrit dans `init.api` l'API
retenue.

`IsApiSupported` et `GetSupportedApis` disent ce qui est COMPILÉ, sans toucher au matériel : une API présente peut
encore échouer à la création. Le dorsal logiciel n'a besoin d'aucune carte graphique et peut tourner sans fenêtre :
c'est lui que prend l'exemple « premier rendu logiciel ».

## Membres

### `CreateForApi`

Crée un périphérique pour l'API nommée. Rend `nullptr` si l'API n'est pas compilée ou si son initialisation échoue ;
rien n'est alors à détruire.

### `Destroy`

Arrête et libère un périphérique créé par la fabrique, puis remet le pointeur à `nullptr`. Détruis d'abord les
ressources que tu as créées avec lui.
