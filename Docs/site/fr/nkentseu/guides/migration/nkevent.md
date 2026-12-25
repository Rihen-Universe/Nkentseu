---
titre: Migration de NKEvent : anciens et nouveaux noms
resume: Les anciens noms de NKEvent et leurs noms anglais, tirés des tables de renommage.
ordre: 91
versions: dev
cles: migration renommage anciens noms nouveaux noms anglais énumérations en-têtes nkevent
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

Le guide complet et la méthode : [Passer aux noms anglais](@/guides/migration-noms-anglais).

## Les noms

| Ancien nom | Nouveau nom | Genre |
|---|---|---|
| `detail::NkDecouperMots` | `detail::NkSplitWords` | fonction |
| `detail::NkLireNombre` | `detail::NkReadNumber` | fonction |
| `NkClavierMutation` | `NkKeyboardMutation` | fonction |
| `NkEstToucheRetour` | `NkIsReturnKey` | fonction |
| `NkSautePrefixes` | `NkSkipPrefixes` | fonction |
| `NkSepareAltGr` | `NkSplitAltGr` | fonction |
| `NkToucheDisposition` | `NkLayoutKey` | fonction |
| `NkToucheDispositionHorsWindows` | `NkLayoutKeyNonWindows` | fonction |
| `NkToucheDuCaractere` | `NkKeyFromCharacter` | fonction |
| `NkTextCompositionEvent::Copier` | `NkTextCompositionEvent::Copy` | méthode |
| `NkAxisManager::mCourant` | `NkAxisManager::mCurrent` | champ |
| `NkBindingsReport::appliquees` | `NkBindingsReport::applied` | champ |
| `NkBindingsReport::erreurs` | `NkBindingsReport::errors` | champ |
| `NkDropFileData::deplacer` | `NkDropFileData::move` | champ |
| `NkGestureRecognizer::mDansAppel` | `NkGestureRecognizer::mInCall` | champ |

## Les en-têtes renommés

| Ancien chemin | Nouveau chemin |
|---|---|
| `Kernel/Runtime/NKEvent/src/NKEvent/NkToucheDisposition.h` | `Kernel/Runtime/NKEvent/src/NKEvent/NkLayoutKey.h` |
