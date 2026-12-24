---
titre: NKGui : brancher une fonction, une lambda ou une méthode sur un Callback
resume: La table des rappels associe un nom de Callback du document à un appelable (fonction libre, lambda capturante, méthode), par-dessus l'unique point d'entrée NkGuiCallbackFn. Une seule signature, et chaque Callback sans destinataire est compté et nommé.
ordre: 74
versions: dev
cles: nkgui rappel callback brancher lambda methode nkfunction table nom pont trampoline sansdestinataire branches remplaces
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## La demande

Rodolf, le 27/09/2026 : « est-ce que le système pour brancher une fonction ou méthode ou lambda sur les événements
callback et autres de `.nkgui` est déjà en place ? » La réponse mesurée : le **fil** existait, le **branchement** non.

```cpp fragment
using NkGuiCallbackFn = void (*)(const NkGuiAppelCallback &, void *);
```

C'est un pointeur de fonction nu, et il n'y en a **qu'un** pour tout le document. D'où trois gênes :

1. pas de table par nom : l'application reçoit tous les appels et écrit elle-même la chaîne de
   `if (appel.nom == "sauver")` ;
2. une lambda **capturante** ne s'y branche pas : elle ne se convertit pas en pointeur de fonction ;
3. une **méthode** non plus : il faut passer `this` dans le `void *` et écrire un trampoline statique, à la main, dans
   chaque application. Le banc d'interaction répétait ce geste six fois.

## Ce que fait `NkGuiRappels.h`

Tu branches un nom sur un appelable :

```cpp fragment
rappels.Brancher("sauver", [&](const NkGuiAppelCallback &) { Sauver(); });
```

- **La table ne remplace pas `NkGuiCallbackFn`, elle le consomme** : elle **est** un `NkGuiCallbackFn` (`Pont`) qui
  reçoit la table dans son `void *`. Il n'y a qu'un chemin par lequel un `Callback` atteint l'application, donc une
  seule vérité. Une application qui préfère le pointeur nu continue de marcher.
- **L'appelable n'est pas réécrit** : c'est `NkFunction` (NKContainers), sans bibliothèque standard, qui prend déjà les
  quatre formes nommées par Rodolf (fonction libre, lambda capturante, méthode, méthode constante).

## Une seule signature

Une surcharge `Brancher(nom, NkFunction<void()>)` pour les rappels qui ignorent leurs arguments était tentante. Elle
aurait été une ambiguïté, pas un confort : une lambda ne se convertit que vers une des deux signatures, le compilateur
doit essayer les deux, et le jour où ça échoue, le message parle de résolution de surcharge et non du rappel. Le
paramètre s'ignore en trois caractères ; l'ambiguïté, non.

## Le silence est compté

Un `Callback "sauver"` sans destinataire ne disparaît pas : il est compté (`sansDestinataire`) et le dernier est
**nommé** (`dernierSansDestinataire`). Sans le nom, le compteur dit qu'il manque quelque chose sans dire quoi. Le
27/09 avait débusqué sept abandons silencieux de ce genre.

Brancher deux fois le même nom est légitime (un panneau qui reprend la main), mais un total qui confond les deux ne
voit pas un remplacement. D'où deux chiffres : `branches` (noms neufs) et `remplaces` (noms rebranchés).
