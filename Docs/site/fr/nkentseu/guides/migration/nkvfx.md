---
titre: Migration de NKVFX : anciens et nouveaux noms
resume: Les anciens noms de NKVFX et leurs noms anglais, tirés des tables de renommage.
ordre: 91
versions: dev
cles: migration renommage anciens noms nouveaux noms anglais énumérations en-têtes nkvfx
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

Le guide complet et la méthode : [Passer aux noms anglais](@/guides/migration-noms-anglais).

## Les noms

| Ancien nom | Nouveau nom | Genre |
|---|---|---|
| `vfx::NkVfxBilanLumieres3D` | `vfx::NkVfxLightStats3D` | structure |
| `vfx::NkVfxEffetInfo` | `vfx::NkVfxEffectInfo` | structure |
| `vfx::NkVfxLumiere3D` | `vfx::NkVfxLight3D` | structure |
| `vfx::NkVfxPlan` | `vfx::NkVfxPlane` | structure |
| `vfx::NkVfxLirePosition` | `vfx::NkVfxReadPosition` | alias de type |
| `vfx::NkVfxAvancerEffet` | `vfx::NkVfxAdvanceEffect` | fonction |
| `vfx::NkVfxCreerStockageEffet` | `vfx::NkVfxCreateEffectStore` | fonction |
| `vfx::NkVfxInstancesEffet` | `vfx::NkVfxEffectInstances` | fonction |
| `vfx::NkVfxLumieresDesBraises` | `vfx::NkVfxLightsFromEmbers` | fonction |
| `vfx::NkVfxBilanLumieres3D::braises` | `vfx::NkVfxLightStats3D::embers` | champ |
| `vfx::NkVfxBilanLumieres3D::debordees` | `vfx::NkVfxLightStats3D::overflowed` | champ |
| `vfx::NkVfxBilanLumieres3D::fusionnees` | `vfx::NkVfxLightStats3D::merged` | champ |
| `vfx::NkVfxBilanLumieres3D::lumieres` | `vfx::NkVfxLightStats3D::lights` | champ |
| `vfx::NkVfxBilanLumieres3D::refusees` | `vfx::NkVfxLightStats3D::rejected` | champ |
| `vfx::NkVfxEffetInfo::additif` | `vfx::NkVfxEffectInfo::additive` | champ |
| `vfx::NkVfxEffetInfo::emetteurs` | `vfx::NkVfxEffectInfo::emitters` | champ |
| `vfx::NkVfxEffetInfo::ligneErreur` | `vfx::NkVfxEffectInfo::errorLine` | champ |
| `vfx::NkVfxEffetInfo::plafond` | `vfx::NkVfxEffectInfo::cap` | champ |
| `vfx::NkVfxEffetInfo::raison` | `vfx::NkVfxEffectInfo::reason` | champ |
| `vfx::NkVfxLumiere3D::nb` | `vfx::NkVfxLight3D::count` | champ |
| `vfx::NkVfxPlan::axeX` | `vfx::NkVfxPlane::axisX` | champ |
| `vfx::NkVfxPlan::axeY` | `vfx::NkVfxPlane::axisY` | champ |
| `vfx::NkVfxPlan::lirePosition` | `vfx::NkVfxPlane::readPosition` | champ |
| `vfx::NkVfxPlan::origine` | `vfx::NkVfxPlane::origin` | champ |
| `vfx::NK_VFX_BRAISES_3D_MAX` | `vfx::NK_VFX_EMBERS_3D_MAX` | variable |
| `vfx::NK_VFX_LUMIERES_3D_MAX` | `vfx::NK_VFX_LIGHTS_3D_MAX` | variable |
