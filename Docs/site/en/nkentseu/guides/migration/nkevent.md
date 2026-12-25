---
titre: Migrating NKEvent: former and new names
resume: The former names of NKEvent and their English names, taken from the renaming tables.
ordre: 91
versions: dev
cles: migration renaming former names new names english enumerations headers nkevent
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

The whole guide and the method: [Moving to the English names](@/guides/migration-noms-anglais).

## The names

| Former name | New name | Kind |
|---|---|---|
| `detail::NkDecouperMots` | `detail::NkSplitWords` | function |
| `detail::NkLireNombre` | `detail::NkReadNumber` | function |
| `NkClavierMutation` | `NkKeyboardMutation` | function |
| `NkEstToucheRetour` | `NkIsReturnKey` | function |
| `NkSautePrefixes` | `NkSkipPrefixes` | function |
| `NkSepareAltGr` | `NkSplitAltGr` | function |
| `NkToucheDisposition` | `NkLayoutKey` | function |
| `NkToucheDispositionHorsWindows` | `NkLayoutKeyNonWindows` | function |
| `NkToucheDuCaractere` | `NkKeyFromCharacter` | function |
| `NkTextCompositionEvent::Copier` | `NkTextCompositionEvent::Copy` | method |
| `NkAxisManager::mCourant` | `NkAxisManager::mCurrent` | field |
| `NkBindingsReport::appliquees` | `NkBindingsReport::applied` | field |
| `NkBindingsReport::erreurs` | `NkBindingsReport::errors` | field |
| `NkDropFileData::deplacer` | `NkDropFileData::move` | field |
| `NkGestureRecognizer::mDansAppel` | `NkGestureRecognizer::mInCall` | field |

## The renamed headers

| Former path | New path |
|---|---|
| `Kernel/Runtime/NKEvent/src/NKEvent/NkToucheDisposition.h` | `Kernel/Runtime/NKEvent/src/NKEvent/NkLayoutKey.h` |
