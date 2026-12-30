# NKSL : Roadmap

Documentation du code (30/12/2026) : chaque déclaration publique des en-têtes
porte son bloc Doxygen ; le relevé du module rend 0 déclaration sans `@brief`.
Reste à faire : remettre les accents dans les commentaires écrits sans accents.

## État

Le compilateur produit les huit sorties : GLSL OpenGL, GLSL Vulkan, SPIR-V, HLSL DirectX 11,
HLSL DirectX 12, MSL, C++ et bytecode. La conversion de nuanceurs existants et la machine
virtuelle du rendu logiciel sont en place. Le type `half` (16 bits) est natif sur les cibles
de carte graphique depuis le 25/07/2026, en scalaire seulement.

Les limitations connues sont tenues dans `src/NKSL/README.md`, section « Limitations connues » :
on ne les recopie pas ici.

## Ce qui reste

La liste de travail vit dans `src/NKSL/README.md`, section « Roadmap » (mise à jour le 11/12/2026
d'après le code). En résumé :

- analyse sémantique complète (aujourd'hui, une variable non déclarée peut passer sans erreur) ;
- macros `#define` à paramètres dans le préprocesseur ;
- optimiseur (code mort, repli des constantes) ;
- cible WGSL ;
- constantes de spécialisation Vulkan ;
- nuanceurs de géométrie DirectX 12 ;
- vecteurs `half` ;
- un corpus de nuanceurs de référence pour les tests.

## À trancher

- `NK_SLTokenKind_Op_Not` (`Frontend/NkSLLexer.h`) n'est produit par aucun chemin du lexeur :
  le caractère `!` rend `NK_SLTokenKind_Op_Lnot`. Jeton mort à retirer, ou à brancher ; son
  commentaire le dit. Ne pas le confondre avec `NK_SLOp_Op_Not` du bytecode
  (`VM/NkSLByteCode.h`), qui sert la fonction intégrée `op_not`.
