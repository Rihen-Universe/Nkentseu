# Conventions de code — Nkentseu

> **Statut : obligatoire.** À lire avant toute contribution, par un humain
> comme par un agent.
>
> **Référence normative : les modules `Kernel/Foundation/` et `Kernel/System/`.**
> Ils sont considérés conformes. Sur un point non traité ici, ouvrir
> `Kernel/System/NKThreading/src/NKThreading/NkMutex.h` ou
> `Kernel/Foundation/NKContainers/src/NKContainers/Sequential/NkVector.h` et
> faire comme eux — **pas** comme le fichier qu'on modifie, qui peut être
> antérieur à ces règles.
>
> **Portée : tout le dépôt**, moteur comme applications (NKCode, NkAnimaEditor,
> outils).
>
> ℹ️ Le guide détaillé de **nommage et documentation**
> (`NOMENCLATURE_ET_DOCUMENTATION.md`) vit dans `Pcp/`, qui est **exclu du dépôt**
> par `.gitignore`. Il n'est donc pas visible depuis un clone : ce fichier-ci
> rappelle l'essentiel pour rester utilisable sans lui.

> ### ⚠️ SI TU LIS CECI DEPUIS UN WORKTREE, IL TE MANQUE LES RÈGLES (2026-08-14)
>
> Ce fichier est **suivi par git**, donc présent partout. **Ce n'est pas le cas
> des documents qui portent les règles et les décisions d'architecture** — ils
> sont dans le `.gitignore`, donc **absents de tout worktree neuf**, et rien ne
> signale leur absence : le dépôt a l'air complet.
>
> Manquent notamment `CLAUDE.md` (**règles git multi-agents, conventions, et
> TOUS les blocs de décision** — substrat de graphe unique NKGraph, substrats
> animation/comportement, exclusivité NKCanvas/NKRenderer),
> `GUIDE_GIT_MULTI_AGENTS.md`, `ETAT_TRAVAUX.md`, `PLATEFORMES_ETAT.md`,
> `PRINCIPES_CONCEPTION.private.md` et `Engine/Noge/CONTINUATION.md` — ce dernier
> listant les fichiers **VERROUILLÉS** par un autre agent.
>
> **Parade, à faire avant d'écrire une ligne de code :**
> ```
> cp ../Nkentseu/CLAUDE.md .
> cp ../Nkentseu/GUIDE_GIT_MULTI_AGENTS.md .
> ```
> (adapter si le dossier principal n'est pas `../Nkentseu`).
>
> **Pourquoi ça compte :** l'audit du 14/08 a trouvé un fork de 5 211 lignes du
> lecteur PDF, deux `NkSWPixel`, et un **troisième** sélecteur de dossier écrit un
> mois après la règle qui l'interdisait. Une règle absente du répertoire où l'on
> travaille n'est pas une règle. Détail complet et question de fond — faut-il
> verser ces documents au suivi git ? — dans `GUIDE_GIT_MULTI_AGENTS.md` § 8bis,
> **non tranchée**, arbitrage de Rodolf.

---

## 1. Une instruction par ligne

Une ligne porte **une seule instruction**. Pas de point-virgule multiple, pas de
corps de condition sur la ligne du `if`.

```cpp
// CONFORME
int32 width = 0;
int32 height = 0;
if (!ready) {
    return false;
}

// NON CONFORME
int32 width = 0; int32 height = 0;
if (!ready) { return false; }
if (!ready) return false;
```

**Pourquoi**, par ordre d'importance :

1. **Le débogueur travaille par ligne.** Sur `if (!ready) return false;`, aucun
   point d'arrêt ne permet de s'arrêter *avant* le `return`. On perd l'outil au
   moment précis où il servirait.
2. **Le diff redevient lisible.** Modifier la seconde instruction d'une ligne
   double fait apparaître la première comme modifiée : la revue porte sur du
   bruit.
3. **La couverture de code devient exploitable.** Une ligne à deux instructions
   compte comme couverte dès que la première s'exécute.

**Exception unique et bornée** : une table d'aiguillage dont chaque cas tient en
un appel, où l'alignement porte le sens mieux que la version éclatée.

```cpp
// TOLERE
switch (kind) {
    case NkPathVerb::Move:  out.MoveTo(x, y);  break;
    case NkPathVerb::Line:  out.LineTo(x, y);  break;
    case NkPathVerb::Close: out.Close();       break;
}
```

Dès qu'un cas demande deux instructions ou une condition, la table s'éclate.

---

## 2. Indentation stricte des commentaires

Un commentaire s'indente **exactement comme la ligne qu'il décrit**. Jamais en
colonne 0 dans un bloc, jamais décalé d'un cran.

```cpp
// CONFORME
void NkCanvas::FillPath(const NkPath &path, bool evenOdd) {
    // La couverture est bornée à la boîte du tracé : remettre à zéro un tampon
    // de la taille de la page pour chaque tracé coûtait des giga-octets.
    int32 x0 = 0;
    int32 y0 = 0;

    for (int32 y = y0; y < y1; ++y) {
        // Les pixels hors boîte gardent leur valeur : c'est tout l'intérêt.
        if (!cov[y]) {
            continue;
        }
    }
}

// NON CONFORME
void NkCanvas::FillPath(const NkPath &path, bool evenOdd) {
// Commentaire en colonne 0 : se lit comme appartenant à un autre bloc.
    int32 x0 = 0;
        // Décalé d'un cran sans raison.
    int32 y0 = 0;
}
```

**Pourquoi.** Un commentaire désaligné se lit comme appartenant à une autre
portée. Sur une fonction longue, il fait croire à une structure qui n'existe
pas — et c'est ainsi qu'on finit par modifier la mauvaise branche.

### 2.1 Commentaire de fin de ligne

Séparé du code par **deux espaces au minimum**. On ne cherche **pas** à aligner
verticalement plusieurs commentaires consécutifs : le premier renommage de
variable détruit l'alignement et produit un diff inutile.

```cpp
// CONFORME
int32 timeout = 5000;  // délai réseau typique
NkString name;         // alignement fortuit, non contraignant

// NON CONFORME — alignement forcé, à maintenir à la main
int32 timeout      = 5000;   // délai
NkString name;               // nom
```

### 2.2 Commentaire de bloc

Il précède le bloc, à son indentation, sans ligne vide qui le détacherait de ce
qu'il décrit.

```cpp
    // ── Liste d'arêtes actives ──
    // Sans elle, chaque sous-ligne reparcourt toutes les arêtes de la page.
    NkVector<int32> active;
```

---

## 3. Fond des commentaires

Un commentaire dit **pourquoi**, jamais **quoi** : le code dit déjà le quoi.

```cpp
// UTILE — explique une décision non évidente
mutex.Lock();  // requis : accès depuis le thread de rendu

// INUTILE — répète le code
int32 timeout = 5000;  // assigne 5000 à timeout
```

Sont particulièrement attendus : les **pièges** rencontrés, les **mesures** qui
justifient un choix, et les **limites assumées**. Un commentaire qui a coûté une
heure de diagnostic vaut d'être écrit.

---

## 4. En-tête de fichier

Un seul bloc, en tête du fichier, lisible par Doxygen (décision de Rodolf, 29/12/2026 : « pourquoi pas
/** @file … @author … @brief … */ en y ajoutant le copyright a la place de » l'ancien gabarit, et « je vois ainsi
dans certain fichier les doublon ») :

```cpp
/**
 * @file NkMutex.h
 * @brief Ce que fait le fichier, en une ou deux phrases.
 * @details Points saillants de l'implémentation, algorithmes qui méritent d'être nommés, choix de conception.
 *          (Facultatif : seulement s'il y a quelque chose à dire.)
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_<MODULE>_<FICHIER>_H__
#define __NKENTSEU_<MODULE>_<FICHIER>_H__
```

Le `#pragma once` **et** la garde nommée : les deux, pas l'un ou l'autre.

Ce bloc est le seul en-tête du fichier : il remplace la ligne `// AUTEUR : …` et l'ancien gabarit en `//`
(« Description », « Auteur », « Copyright »). Un fichier qui porte plusieurs blocs d'en-tête (doublons) les fond
dans celui-ci : la description va dans `@brief`, le reste utile (conception, caractéristiques) dans `@details` ; les
lignes « Date », « License : Proprietary… » disparaissent, `@copyright` les couvre. Le nom s'écrit toujours en
entier, le nom de famille d'abord : « TEUGUIA TADJUIDJE Rodolf Séderis ».

Le copyright porte toujours ce nom (décision de Rodolf, 29/12/2026 : « le copyright normal c'est mon nom donc ne
met jamais rihen seule c'est ma proprieter » ; « je garde tout les droit » ; « pas de tiret long et au lieux de dire
rihen universe met juste rihen tech ») :

- jamais « Rihen » seul : `@copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits
  réservés.` ; pas de tiret long, et « Rihen Tech », pas « Rihen Universe » ;
- aucune phrase n'accorde un droit (ni « utilisation autorisée », ni « modification autorisée ») : tous les droits
  sont gardés, LICENSE fait foi ;
- les variantes anciennes (« (c) 2024-2026 Rihen », « All rights reserved », « Licence Propriétaire - … ») se
  remplacent par le bloc du gabarit ;
- le copyright d'un tiers (code externe, bibliothèque importée) ne se touche jamais.

---

## 5. Nommage — rappel

| Élément | Forme | Exemple |
|---|---|---|
| Classe, structure, énumération | `PascalCase` préfixé `Nk` | `NkPdfCanvas` |
| Méthode publique | `PascalCase` | `FillPath()` |
| Méthode privée | `PascalCase` | `Rasterize()` |
| Membre privé ou protégé | `mPascalCase` | `mClipStack` |
| Membre public | sans `m` (forme en attente de Rodolf, voir § 5 ci-dessous) | |
| Variable locale | `camelCase` | `edgeCount` |
| Constante, macro | `UPPER_SNAKE_CASE` | `NK_PDF_STREAM` |
| Valeur d'énumération | `NK_<Type sans Nk>_<Mots_De_La_Valeur>` | `NkKeyType::NK_KeyType_Left_Shift` |
| Fonction DSL utilisateur (Jenga) | `minuscules` | `consoleapp()` |

**Pas de `snake_case`** pour les fonctions et les types, en C++ comme en Python.

### 5.1 Énumérations — décision de Rodolf, 04/10/2026 (remplace celle du 29/09)

```cpp
enum class NkKeyType {
    NK_KeyType_Value_0,
    NK_KeyType_Left_Shift,
    NK_KeyType_F1
};
enum class NkGraphicsApi { NK_GraphicsApi_OpenGL, NK_GraphicsApi_DX11, NK_GraphicsApi_Vulkan };
```

- Le **type** garde son nom `NkPascalCase` (`NkKeyType`).
- Chaque **valeur** s'écrit `NK_` + le nom du type **sans** `Nk` + les mots de la valeur,
  chacun avec une majuscule, séparés par `_` (Upper_Snake_Case). Vaut aussi pour les
  `enum class` : c'est redondant avec `NkKeyType::`, mais cohérent et retrouvable partout.
- Les **sigles** gardent leur écriture usuelle : `OpenGL`, `DX11`, `IK`, `UI`, `GPU`.
- **Pourquoi** : les en-têtes système définissent des MACROS, qui ignorent espaces de noms et
  `enum class` — Windows (`DELETE`, `ERROR`, `IGNORE`, `OPAQUE`, `TRANSPARENT`, `IN`, `OUT`,
  `min`, `max`…), X11 (`None`, `Status`, `Bool`, `Success`, `Always`, `KeyPress`…), Linux et
  Android (`KEY_A`, `AKEYCODE_A`…). Une valeur nommée `None` ou `Delete` casse la
  compilation sur une plateforme et pas sur l'autre. Aucun en-tête système ne définit
  `NK_KeyType_…` : plus de collision, et la valeur se reconnaît d'un coup d'œil (projet,
  type, valeur). Les formes `Nk_<Type>_<Valeur>` (29/09) et `NK_<VALEUR>` sont abandonnées.
- **Contrôles automatiques** (lancés avec les bancs) : (1) un vérificateur refuse toute valeur
  d'énumération qui ne suit pas `NK_<Type>_<Mots>` ; (2) un banc de collision compile un
  fichier qui inclut `windows.h` (et X11 sous Linux) **avec** tous les en-têtes Nkentseu.
- **Mise en conformité** : par une refonte globale décidée par Rodolf (dans tous les dépôts,
  publics et privés, chaque usage mis à jour, compilation et bancs verts module par module) —
  exception explicite à la règle du §6.

### 5.2 Langue du code — décision de Rodolf, 28/12/2026

« Le code doit être propre, indenté, une instruction par ligne, et des commentaires. Seuls les
commentaires sont en français, le reste en anglais. »

- **En français** : les commentaires, et eux seuls (avec la documentation et les messages de commit).
- **En anglais** : tout le reste. Types, fonctions, membres, variables, valeurs d'énumération, noms de
  fichiers et de dossiers, macros, arguments de la ligne de commande, clés de commandes et de fichiers
  de réglages, textes de journal destinés au développeur.
- Le texte montré à l'utilisateur passe par la traduction de l'application, pas par un nom de code.
- Les anciens noms français restent lisibles par l'en-tête des anciens noms (`NkLegacyNames.h`) le temps
  de la migration ; on n'en écrit plus de neufs.

### 5.3 Documentation des déclarations

Chaque déclaration publique (classe, structure, énumération, fonction, membre public) porte un commentaire
de documentation `///` en français, avec les marques :

```cpp
/// @brief Ce que fait la fonction, en une phrase.
/// @param pixels Le tableau lu, jamais nul.
/// @param count Le nombre de pixels.
/// @return Le nombre de pixels écrits.
/// @note Une limite assumée, un piège, une mesure.
template <typename T> // @tparam T : sur un patron
```

`@brief` toujours ; `@param`, `@return` et `@tparam` dès qu'il y en a ; `@note` pour ce qu'il faut savoir.

### 5.4 Forme et construction

- La forme suit `.clang-format` à la racine du dépôt (tabulations, 120 colonnes) ; ne reformater que ce
  qu'on touche (§ 6).
- Aucune bibliothèque standard (`std::`, en-têtes standard) dans le code Nkentseu ; les conteneurs, la
  mémoire et les chaînes viennent du noyau.
- Zéro avertissement à la construction.

### 5.5 Taille des fichiers — décision de Rodolf, 29/12/2026

> « les fichier qui ont plus de 3000 [lignes] c'est pas normale car on dois pouvoir subdiviser en plusieurs
> fichier pour facilement sy retrouver. »

- Aucun fichier source ne dépasse **3 000 lignes**. Au-delà, on le découpe en plusieurs fichiers, chacun
  avec une seule responsabilité. On vise 1 500 lignes au plus par morceau.
- Un en-tête découpé garde son nom et inclut ses morceaux : le chemin que les autres modules incluent ne
  change pas.
- Un `.cpp` se découpe par groupe de fonctions, par exemple `NkPanels.cpp`, `NkPanelsLayout.cpp` et
  `NkPanelsInput.cpp`. Le code ne change pas : on le déplace.
- Aucun fichier n'est trop gros pour se découper (Rodolf, 29/12/2026 : « meme si c'est trop gros on dois trouver
  comment decouper »). Un très gros fichier se découpe en plusieurs passes. Les données générées (polices, tables)
  se découpent aussi : leur outil écrit plusieurs morceaux de 1 500 lignes au plus, et un en-tête les rassemble ;
  preuve, les octets rassemblés sont identiques à ceux d'avant.
- Les fichiers des tiers ne se touchent jamais (Rodolf, 29/12/2026 : « les fichier tier on ne les touches pas on ne
  touche que nos fichiers ») : ni découpage, ni propreté, ni noms, ni documentation, ni en-tête. Est d'un tiers un
  fichier rangé dans `Externals/`, `third_party/` ou `vendor/`, ou dont l'en-tête porte la licence d'un autre auteur
  (BSD, MIT, zlib, Apache, domaine public). Dans le doute, on n'y touche pas. Du code d'un tiers collé dans un de nos
  fichiers se déplace tel quel dans son propre fichier, avec sa licence.

### 5.6 Le nom d'un fichier dit ce qu'il contient — décision de Rodolf, 29/12/2026

> « comment dans likwat un fichier peut sappeler nkdemo3d? il doit avoir un nom identifable et correct »

- Le nom d'un fichier se lit comme son contenu : on doit savoir, sans l'ouvrir, ce qu'on y trouve. Par
  exemple, `NkViewportSceneRender.cpp` pour le rendu de la scène de la vue 3D.
- Interdits dans le code d'un produit : un nom hérité d'une origine (`Demo`, `Port`, `Copy`, `Old`, `New`,
  `V2`), un nom vague (`Common`, `Misc`, `Utils`, `Stuff`, `Helpers` sans objet) et un nom de banc (`Probe`,
  `Test`) hors des dossiers de bancs.
- Un fichier mal nommé se renomme avec tous ses `#include` et sa ligne dans le `.jenga`, comme un nom public.

---

### 5.7 Le préfixe `m` dit la visibilité — décision de Rodolf, 29/12/2026

« toute variable public doit juste etre sans m c'est priver qui est avec m que lon soit ou pas dans struc class
enum ou autre. »

- Un membre **privé ou protégé** porte le préfixe `m` (`mClipStack`), dans une `class` comme dans une `struct`.
- Un membre **public** ne le porte jamais, dans une `struct` comme dans une `class`.
- Ce n'est donc plus le mot-clé `struct` ou `class` qui décide, mais la visibilité.
- La casse d'un membre public sans `m` (garder `x`, `width` ou écrire `X`, `Width`) attend la réponse de Rodolf ;
  en attendant, on ne renomme pas la casse des membres publics, on retire seulement le `m` qu'ils porteraient.

---

## 6. Application

**Nouveau fichier** : conforme dès le premier commit, sans exception.

**Fichier existant** : mis en conformité **sur les parties qu'on touche
réellement**. On ne reformate pas un fichier entier au passage — un diff de
800 lignes dont 5 sont du vrai changement ne peut pas être relu, et c'est ainsi
qu'un défaut passe inaperçu.

**Revue** : un manquement à ces règles est un motif de retour légitime, au même
titre qu'un nom mal choisi.

## Arithmetique de pointeur : jamais avant le controle de nullite

**`ptr + off` sur un pointeur nul detruit TOUS les controles de nullite en aval.**
Le resultat n'est pas nul — il est non nul et invalide. Le `if (!ptr)` que
l'appelant a ecrit, qui est la et qui est juste, **laisse passer**. Au lieu d'un
plantage propre au premier dereferencement, on obtient un acces a une adresse
arbitraire.

```cpp
// FAUX — l'echec devient invisible pour tout le monde en aval
return {(uint8 *)ms.pData + off, mapSz};

// JUSTE — l'echec reste un echec
if (FAILED(hr) || !ms.pData)
    return {};
return {(uint8 *)ms.pData + off, mapSz};
```

Corollaire : ne jamais rendre un pointeur nul **accompagne d'une taille non
nulle**. L'appelant y lirait une plage qu'il croit valide.

Trouve le 15 aout 2026 sur **six sites du NKRHI, dans les quatre dorsales** —
et une septieme fois dans du code ecrit une heure plus tot, sauve par un
`off = 0` de hasard. Le defaut se cachait **derriere une protection apparente** :
c'est pourquoi il a survecu partout. L'evidence ne suffit pas ; il faut le
savoir.
