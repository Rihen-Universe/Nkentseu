---
titre: Migration de NKThreading : anciens et nouveaux noms
resume: Les anciens noms de NKThreading et leurs noms anglais, tirés des tables de renommage.
ordre: 91
versions: dev
cles: migration renommage anciens noms nouveaux noms anglais énumérations en-têtes nkthreading
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

Le guide complet et la méthode : [Passer aux noms anglais](@/guides/migration-noms-anglais).

## Les noms

| Ancien nom | Nouveau nom | Genre |
|---|---|---|
| `threading::NkCrochetAttenteEtat` | `threading::NkWaitHookState` | fonction |
| `threading::NkLireCrochetAttente` | `threading::NkGetWaitHook` | fonction |
| `threading::NkPoserCrochetAttente` | `threading::NkSetWaitHook` | fonction |
| `threading::NkThreadLocal::Maillon::suivant` | `threading::NkThreadLocal::Maillon::next` | champ |
| `threading::NkThreadLocal::Maillon::valeur` | `threading::NkThreadLocal::Maillon::value` | champ |
| `threading::NkThreadLocal::Registre::tete` | `threading::NkThreadLocal::Registre::head` | champ |
