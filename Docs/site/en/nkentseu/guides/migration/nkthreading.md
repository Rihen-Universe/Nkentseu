---
titre: Migrating NKThreading: former and new names
resume: The former names of NKThreading and their English names, taken from the renaming tables.
ordre: 91
versions: dev
cles: migration renaming former names new names english enumerations headers nkthreading
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

The whole guide and the method: [Moving to the English names](@/guides/migration-noms-anglais).

## The names

| Former name | New name | Kind |
|---|---|---|
| `threading::NkCrochetAttenteEtat` | `threading::NkWaitHookState` | function |
| `threading::NkLireCrochetAttente` | `threading::NkGetWaitHook` | function |
| `threading::NkPoserCrochetAttente` | `threading::NkSetWaitHook` | function |
| `threading::NkThreadLocal::Maillon::suivant` | `threading::NkThreadLocal::Maillon::next` | field |
| `threading::NkThreadLocal::Maillon::valeur` | `threading::NkThreadLocal::Maillon::value` | field |
| `threading::NkThreadLocal::Registre::tete` | `threading::NkThreadLocal::Registre::head` | field |
