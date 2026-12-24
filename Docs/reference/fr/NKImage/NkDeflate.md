---
classe: NkDeflate
---
# NkDeflate

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

La compression des PNG : décompresser un flux DEFLATE (RFC 1951) ou zlib (RFC 1950), et compresser en zlib. Le
décodeur est adapté de stb_image v2.16 (domaine public, Sean Barrett).

## Description

**Une compression réelle.** `Compress()` écrit un seul bloc Huffman FIXE (BTYPE=01) avec une recherche LZ77 : le flux
zlib produit se lit avec n'importe quel décompresseur standard, et il compresse vraiment. Mesure du 13/09/2026 sur des
maillages : × 3,86 sur 448 octets, × 2,02 sur 9 240, × 1,22 sur 317 856, soit le niveau d'un zlib -6 sur les petits
volumes. Le paramètre `level` est ignoré : la table de Huffman est fixe, il n'y a pas de niveaux.

**Une documentation qui mentait.** Le commentaire de la classe disait autrefois « deflate minimal (blocs stockés, sans
compression) ». Ce n'était plus vrai depuis que `Compress()` écrit du Huffman fixe et du LZ77 (`NkImage.cpp`, section
« DEFLATE réel »). Un lot entier a failli être écrit pour « ajouter un compresseur au dépôt » sur la foi de cette
phrase. Une documentation est un instrument : quand elle ment, elle coûte autant qu'un témoin muet.

**La lecture des bits.** DEFLATE range les bits poids faible d'abord : le premier bit du premier code est le bit 0 du
premier octet. Le décodeur accumule les octets dans un registre de 32 bits :

```
bits |= octet << nbits    (remplir  : chaque octet entre au-dessus des bits déjà là)
v = bits & masque         (recevoir : on extrait par le bas du registre)
bits >>= n                (consommer : on décale vers le bas)
```

La table rapide de Huffman est indexée directement par les `FAST` (9) bits du bas du registre, qui sont les 9 premiers
bits du code, à l'envers par rapport à l'écriture canonique des codes. Un code plus long passe par la voie lente
(`maxcode`, `firstcode`, `firstsym`).

**Le correctif de l'en-tête zlib.** Selon la RFC 1950, `CMF = in[0]` et `FLG = in[1]`, et le drapeau FDICT (un
dictionnaire prédéfini) est le bit 5 de FLG, PAS celui de CMF. Or `CMF = 0x78`, le cas de presque tous les PNG, a
toujours son bit 5 à 1 (CINFO = 7 dans les 4 bits du haut). L'ancienne version testait `in[0] & 0x20` et rejetait donc
TOUS les PNG courants (`78 9C`, `78 DA`, `78 5E`, `78 01`). Le test correct est `flg & 0x20`, avec `flg = in[1]`.

**Les fils.** Toutes les fonctions sont statiques et sans état modifiable partagé (seules des tables constantes) :
plusieurs fils peuvent compresser ou décompresser en même temps, chacun avec ses propres tampons.

## Membres

### `Decompress`

Lit l'en-tête zlib puis les blocs. La somme Adler-32 de fin de flux n'est PAS vérifiée (elle n'est calculée qu'à
l'écriture, par `Compress`). Le tampon de sortie est fourni par l'appelant, avec sa capacité : le décodage échoue
plutôt que de déborder.

### `DecompressRaw`

Comme `Decompress`, sans en-tête zlib ni somme de contrôle : pour du DEFLATE brut.

### `Compress`

Le tampon rendu dans `out` est alloué par NKMemory : l'appelant le libère avec `memory::NkFree`.
