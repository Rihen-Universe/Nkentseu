# Licences tierces

Registre des œuvres tierces incorporées à Nkentseu, conformément aux règles de
`docs/SOURCES_TIERCES.md`. Chaque entrée note : quoi, où, d'où, sous quelle
licence, et ce que la licence exige.

---

## Modèle de ciel Hosek-Wilkie (tables de coefficients + algorithme de cuisson)

- **Œuvre** : « An Analytic Model for Full Spectral Sky-Dome Radiance »
  (SIGGRAPH 2012) — implémentation d'exemple des auteurs, version **1.4a**
  (22 février 2013).
- **Auteurs** : Lukas Hosek et Alexander Wilkie, Université Charles, Prague.
- **Licence** : **BSD 3 clauses** — usage commercial et redistribution permis ;
  obligation de conserver la mention de copyright ; interdiction d'utiliser le
  nom des auteurs pour promouvoir le produit.
- **Ce qui est incorporé** :
  - `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Environment/ArHosekSkyModelData_RGB.h`
    — tables de coefficients RGB, **copie VERBATIM** de la distribution
    officielle (empreinte SHA-256 vérifiée à la copie :
    `ED5B2C94674CA2249ACA289178DE72821768E6B9F152A16835B944F80FE6A196`).
    L'en-tête de licence d'origine est intact dans le fichier.
  - La cuisson des coefficients (`NkHosekCookRGB`, `NkEnvironmentSystem.cpp`)
    est **adaptée** de `ArHosekSkyModel.c` de la même distribution.
- **Provenance** : distribution source officielle des auteurs
  (`HosekWilkie_SkylightModel_C_Source.1.4a`), page du projet :
  https://cgg.mff.cuni.cz/projects/SkylightModelling/
- **Texte de licence** : reproduit intégralement en tête de
  `ArHosekSkyModelData_RGB.h`.
- **Extension (2026-08-03, même distribution 1.4a, même licence)** — copies
  VERBATIM, SHA-256 vérifiées à la copie :
  - `…/ArHosekSkyModel.inl` — le `ArHosekSkyModel.c` officiel à l'octet près
    (nom changé pour inclusion C++) — `788A6F3D6F9F35D3…`. Porte la cuisson
    spectrale et la fonctionnalité « Alien World » (soleils d'autres
    températures) utilisée par le modèle « Soleil alien » ;
  - `…/ArHosekSkyModel.h` — `0F51B75B7207F336…` ;
  - `…/ArHosekSkyModelData_Spectral.h` — `46459AEFE7CFA147…` ;
  - `…/ArHosekSkyModelData_CIEXYZ.h` — `CD879DC216340D94…`.
  L'intégration spectrale→couleur utilise la table CIE 1931 (observateur 2°,
  11 bandes) — données de référence du standard, validées par sonde : un
  soleil à 5 778 K redonne un ciel terrestre (zénith x,y = 0.243, 0.247).

---

## Modèle de ciel de Prague — variante sol/XYZ (code + jeu de données)

- **Œuvre** : « A Fitted Radiance and Attenuation Model for Realistic
  Atmospheres » (SIGGRAPH 2021) — variante « ground level XYZ » du 2.6.2021.
- **Auteurs** : les auteurs de l'article (équipe d'Alexander Wilkie, Université
  Charles, Prague).
- **Licence** : **BSD 3 clauses** — mêmes conditions que Hosek-Wilkie ci-dessus.
- **Ce qui est incorporé** (SHA-256 vérifiées à la copie) :
  - `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Environment/ArPragueSkyModelGroundXYZ.inl`
    — le `.c` officiel (copié à l'octet près : `015B82133887E8C9…`, nom changé
    pour l'inclure dans une unité C++), **avec UNE modification** signalée par
    un avis en tête de la fonction concernée : dans
    `arpragueskymodelground_double_from_half`, `unsigned long` →
    `unsigned long long`. L'original décale de 32 bits un type qui ne fait que
    32 bits sous Windows (LLP64) : toutes les valeurs du jeu de données se
    décodaient en zéro. Modification permise par la licence BSD ;
  - `…/ArPragueSkyModelGroundXYZ.h` — `87A8C548031141F3…` ;
  - `…/ArPragueSkyModelGroundXYZ_LICENSE.txt` — le texte de licence d'origine ;
  - `Resources/NKRenderer/Sky/SkyModelDataset.dat` (18,4 Mo) —
    `86BF9B864A778994…`.
- **Liaison** : `NkPragueEnsure` / `NkPragueSample` dans
  `NkEnvironmentSystem.cpp` (code Nkentseu, pas une adaptation).
- **Provenance** : distribution publique accompagnant SkyGAN (dossier
  `ArPragueSkyModelGroundXYZ` avec sa licence propre).

---

## En-têtes OpenXR (Khronos Group) — accès aux runtimes VR/AR

- **Œuvre** : en-têtes C de l'API OpenXR, distribution officielle
  **OpenXR-SDK, tag `release-1.1.49`** (github.com/KhronosGroup/OpenXR-SDK).
- **Auteurs** : The Khronos Group Inc.
- **Licence** : **Apache 2.0** (fichiers `Copyright (c) 2017-2025 The Khronos
  Group Inc. — SPDX-License-Identifier: Apache-2.0 OR MIT`) — usage commercial
  et redistribution permis ; obligation de conserver les mentions de copyright
  et le texte de licence.
- **Ce qui est incorporé** : `Externals/Libs/NKOpenXR/include/openxr/` — copies
  **VERBATIM** (en-têtes de licence intacts), SHA-256 vérifiées à la copie :
  - `openxr.h` — `4f7e8774694cca2f…`
  - `openxr_loader_negotiation.h` — `f64fb0b9585eb3ad…`
  - `openxr_platform.h` — `1440b3686aacc2e0…`
  - `openxr_platform_defines.h` — `470e3d1fcec70e55…`
  - `openxr_reflection.h` — `2d3fbac8b7bd9444…`
  - `openxr_reflection_parent_structs.h` — `7b1640b4f7e2e158…`
  - `openxr_reflection_structs.h` — `afc86ac80039cff1…`
  - `LICENSE` (texte Apache 2.0 complet) — `3ddf9be5c28fe27d…`
- **Ce qui n'est PAS incorporé** : le loader Khronos (sources) — le backend
  `NkXrOpenXRBackend` (Kernel/Runtime/NKXR) charge DYNAMIQUEMENT un loader
  fourni à côté de l'exécutable (desktop : openxr_loader.dll d'une release
  Khronos ; Quest : libopenxr_loader.so du SDK Meta), et sait, à défaut,
  découvrir le runtime actif lui-même (code Nkentseu, pas une adaptation).
- **Pourquoi** : les casques (Quest, Pico) n'exposent que le protocole OpenXR ;
  décision de mission `XR_MISSION_IA.md` §1, actée par Rihen le 2026-08-10.
- **Provenance** : clone du dépôt officiel au tag `release-1.1.49`, copie le
  2026-08-10.

## Tables LTC (Linearly Transformed Cosines) — lumières surfaciques

- **Quoi** : deux tables 64×64 RGBA32F (`Resources/NKRenderer/LUT/ltc1.bin`,
  `ltc2.bin`) — matrices inverses M⁻¹ ajustées sur GGX (LTC1) et
  normalisation/Fresnel/horizon (LTC2). Consommées par le shader PBR pour le
  spéculaire physiquement correct des lumières surfaciques.
- **Source** : Eric Heitz, Jonathan Dupuy, Stephen Hill, David Neubelt,
  « Real-Time Polygonal-Light Shading with Linearly Transformed Cosines »
  (SIGGRAPH 2016). Données récupérées le 10 août 2026 depuis le dépôt
  LearnOpenGL (JoeyDeVries/LearnOpenGL, `src/8.guest/2022/7.area_lights/
  ltc_matrix.hpp`), converties en binaire petit-boutiste sans modification
  des valeurs.
- **Licence** : le code d'origine de Heitz et al. est publié sous licence
  MIT (dépôt selfshadow/ltc_code) ; LearnOpenGL publie ses exemples sous
  CC BY-NC 4.0 — les DONNÉES numériques proviennent du dépôt MIT d'origine.
  Attribution conservée ici.

---

## Adobe Glyph List (AGL) — noms de glyphes → Unicode (lecture des PDF Type 1)

- **Œuvre** : `glyphlist.txt` de la « Adobe Glyph List », spécification AGL —
  correspondance publiée entre noms de glyphes PostScript (`/space`, `/alpha`,
  `/eacute`…) et points de code Unicode.
- **Auteurs** : Adobe (dépôt officiel `adobe-type-tools/agl-aglfn`).
- **Licence** : **BSD 3 clauses** (fichier LICENSE.md du dépôt) — usage
  commercial et redistribution permis ; obligation de conserver la mention de
  copyright.
- **Ce qui est incorporé** :
  `Kernel/Runtime/NKMedia/src/NKMedia/Pdf/NkPdfGlyphList.cpp` (la table elle-même
  vit dans `NkPdfGlyphListTable1.inl` et `NkPdfGlyphListTable2.inl`, inclus dans ce
  fichier depuis le 30/12/2026) — les **4281 entrées** de `glyphlist.txt`, converties en table C++ **par script**
  (aucune transcription manuelle), chaque entrée annotée de ses points de code
  d'origine. La table sert au repli de lecture des polices sans `/ToUnicode` :
  `/Encoding /Differences` et encodages en clair des programmes Type 1.
- **Provenance** : `raw.githubusercontent.com/adobe-type-tools/agl-aglfn/`
  `master/glyphlist.txt`, récupéré le 2026-08-11 (78 060 octets).

---

## Microsoft Edge WebView2 SDK — l'aperçu Web de NKCode (Windows)

- **Ce qui est incorporé** : l'EN-TÊTE `Kernel/Runtime/NKWindow/third_party/WebView2/WebView2.h`
  (interfaces COM, généré par MIDL), tel que livré, avec son `LICENSE.txt`. Seul l'en-tête est
  versionné. `WebView2Loader.dll` n'est **jamais** dans git : `Applications/NKCode/tools/webview2_charger.py`
  la récupère à la construction et la pose à côté de `NKCode.exe` ; elle se charge par `LoadLibrary`.
- **Provenance** : paquet NuGet `Microsoft.Web.WebView2` **1.0.2903.40**
  (`nuget.org/packages/Microsoft.Web.WebView2`), récupéré le 2026-11-05.
- **Licence** : BSD-3-Clause — Copyright (C) Microsoft Corporation. All rights reserved. Texte
  intégral : `Kernel/Runtime/NKWindow/third_party/WebView2/LICENSE.txt`.
- **Ce que la licence exige** : conserver la notice de droit d'auteur, la liste des conditions et la
  clause de non-garantie dans les redistributions de code source ET, pour les binaires (le paquet de
  NKCode qui embarque `WebView2Loader.dll`), les reproduire dans la documentation ou les autres
  matériaux livrés — c'est le rôle de cette entrée et du fichier `LICENSE.txt` du paquet ; ne pas
  utiliser le nom de Microsoft pour promouvoir le produit.
- **Le moteur de page** (Edge, runtime Evergreen) n'est PAS redistribué : il est présent sur Windows 11 ;
  absent, NKCode ouvre le navigateur du système.
