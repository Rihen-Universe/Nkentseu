---
titre: Migrating NKVFX: former and new names
resume: The former names of NKVFX and their English names, taken from the renaming tables.
ordre: 91
versions: dev
cles: migration renaming former names new names english enumerations headers nkvfx
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

The whole guide and the method: [Moving to the English names](@/guides/migration-noms-anglais).

## The names

| Former name | New name | Kind |
|---|---|---|
| `vfx::NkVfxBilanLumieres3D` | `vfx::NkVfxLightStats3D` | struct |
| `vfx::NkVfxEffetInfo` | `vfx::NkVfxEffectInfo` | struct |
| `vfx::NkVfxLumiere3D` | `vfx::NkVfxLight3D` | struct |
| `vfx::NkVfxPlan` | `vfx::NkVfxPlane` | struct |
| `vfx::NkVfxLirePosition` | `vfx::NkVfxReadPosition` | type alias |
| `vfx::NkVfxAvancerEffet` | `vfx::NkVfxAdvanceEffect` | function |
| `vfx::NkVfxCreerStockageEffet` | `vfx::NkVfxCreateEffectStore` | function |
| `vfx::NkVfxInstancesEffet` | `vfx::NkVfxEffectInstances` | function |
| `vfx::NkVfxLumieresDesBraises` | `vfx::NkVfxLightsFromEmbers` | function |
| `vfx::NkVfxBilanLumieres3D::braises` | `vfx::NkVfxLightStats3D::embers` | field |
| `vfx::NkVfxBilanLumieres3D::debordees` | `vfx::NkVfxLightStats3D::overflowed` | field |
| `vfx::NkVfxBilanLumieres3D::fusionnees` | `vfx::NkVfxLightStats3D::merged` | field |
| `vfx::NkVfxBilanLumieres3D::lumieres` | `vfx::NkVfxLightStats3D::lights` | field |
| `vfx::NkVfxBilanLumieres3D::refusees` | `vfx::NkVfxLightStats3D::rejected` | field |
| `vfx::NkVfxEffetInfo::additif` | `vfx::NkVfxEffectInfo::additive` | field |
| `vfx::NkVfxEffetInfo::emetteurs` | `vfx::NkVfxEffectInfo::emitters` | field |
| `vfx::NkVfxEffetInfo::ligneErreur` | `vfx::NkVfxEffectInfo::errorLine` | field |
| `vfx::NkVfxEffetInfo::plafond` | `vfx::NkVfxEffectInfo::cap` | field |
| `vfx::NkVfxEffetInfo::raison` | `vfx::NkVfxEffectInfo::reason` | field |
| `vfx::NkVfxLumiere3D::nb` | `vfx::NkVfxLight3D::count` | field |
| `vfx::NkVfxPlan::axeX` | `vfx::NkVfxPlane::axisX` | field |
| `vfx::NkVfxPlan::axeY` | `vfx::NkVfxPlane::axisY` | field |
| `vfx::NkVfxPlan::lirePosition` | `vfx::NkVfxPlane::readPosition` | field |
| `vfx::NkVfxPlan::origine` | `vfx::NkVfxPlane::origin` | field |
| `vfx::NK_VFX_BRAISES_3D_MAX` | `vfx::NK_VFX_EMBERS_3D_MAX` | variable |
| `vfx::NK_VFX_LUMIERES_3D_MAX` | `vfx::NK_VFX_LIGHTS_3D_MAX` | variable |
