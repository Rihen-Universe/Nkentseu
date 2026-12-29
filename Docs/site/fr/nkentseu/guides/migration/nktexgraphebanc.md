---
titre: Migration de NkTexGrapheBanc : anciens et nouveaux noms
resume: Les anciens noms de NkTexGrapheBanc et leurs noms anglais, tirés des tables de renommage.
ordre: 91
versions: dev
cles: migration renommage anciens noms nouveaux noms anglais énumérations en-têtes nktexgraphebanc
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

Le guide complet et la méthode : [Passer aux noms anglais](@/guides/migration-noms-anglais).

## Les noms

| Ancien nom | Nouveau nom | Genre |
|---|---|---|
| `BancAgent` | `BenchAgent` | fonction |
| `BancAgentModele` | `BenchAgentModel` | fonction |
| `BancAtelier` | `BenchWorkshop` | fonction |
| `BancEcart` | `BenchGap` | fonction |
| `BancFaux` | `BenchFake` | fonction |
| `BancIA` | `BenchAI` | fonction |
| `BancIASansModele` | `BenchAINoModel` | fonction |
| `BancMatieres` | `BenchSubstances` | fonction |
| `BancMotifs` | `BenchPatterns` | fonction |
| `BancNoeuds` | `BenchNodes` | fonction |
| `BancNoeudsImages` | `BenchImageNodes` | fonction |
| `BancPile` | `BenchStack` | fonction |
| `BancReglages` | `BenchSettings` | fonction |
| `Contient` | `Contains` | fonction |
| `Refus` | `Refusal` | fonction |
| `Valeur` | `Value` | fonction |
| `Valeur3` | `Value3` | fonction |
| `Verifie` | `Verified` | fonction |
| `sCas` | `sCase` | variable |
| `sRouges` | `sRed` | variable |

## Les en-têtes renommés

| Ancien chemin | Nouveau chemin |
|---|---|
| `Applications/NkTexGrapheBanc/src/ia.h` | `Applications/NkTexGrapheBanc/src/ai.h` |
