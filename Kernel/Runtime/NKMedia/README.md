# NKMedia - Conteneurs, codecs et documents

> **Auteur :** TEUGUIA TADJUIDJE Rodolf Séderis (Rihen)  
> **Licence :** usage régi par le fichier LICENSE à la racine du dépôt  
> **Date :** 2026

---

## En bref (24/12/2026)

**Rôle.** Lire et écrire des médias sans bibliothèque extérieure (ni ffmpeg, ni libopus, ni zlib) :

- **Reconnaître et démultiplexer** un fichier (`NkMediaProbe.h`, `NkMediaDemux.h`) : le conteneur se reconnaît à
  ses premiers octets, puis on liste ses pistes.
- **Vidéo** (`Video/`, `Codecs/Video/`) : lecture (`NkVideoReader`), écriture et enregistrement (`NkVideoWriter`,
  `NkVideoRecorder`), conteneurs MP4 et MOV, AVI, WebM, suites d'images ; codecs H.264 (décodeur et encodeur),
  HEVC, VP8, VP9, AV1, MPEG-1, MPEG-2, Theora.
- **Audio** (`Audio/`, `Codecs/Audio/`, `Codecs/Aac/`, `Codecs/Opus/`) : WAV, AAC (décodeur et encodeur), AMR, Opus
  (CELT et SILK, avec le rééchantillonneur de SILK).
- **Documents** (`Document/`, `Pdf/`) : PDF (lecture, rendu en image, polices), EPUB, LaTeX, archives, pages web.

**Fichiers découpés.** Les six plus gros fichiers (décodeurs AV1, VP9, HEVC et H.264, lecteur vidéo, table des noms
de glyphes du PDF) sont découpés en morceaux `.inl` qui portent le nom du fichier suivi de leur partie (par exemple
`NkAv1DecoderSyntax.inl`). Chaque morceau est inclus à sa place dans le `.cpp` d'origine, ne se compile pas seul et
ne s'inclut nulle part ailleurs.

**Sans bibliothèque standard.** Aucun fichier du module n'inclut `<cmath>`, `<cstring>`, `<cstdio>`, `<cstdlib>` ni
`<new>` : les calculs passent par `NKMath`, la mémoire par `NKMemory`, les fichiers par `NKFileSystem`, les variables
d'environnement par `NKPlatform`. Les types au niveau d'un espace de noms portent le préfixe `Nk`
(`NkMediaZipEntry`, `NkCrawlRules`, `NkDiagArchive`...) ; les anciens noms sont dans le guide de migration du site.

**Dépendances.** `NKCore`, `NKPlatform`, `NKMemory`, `NKContainers`, `NKMath`, `NKLogger`, `NKStream`,
`NKFileSystem`, `NKImage`, `NKFont`, `NKThreading` et `NKTime`, déclarées dans `NKMedia.jenga` par
`nkentseudependson`. Construction par Jenga, depuis la racine du dépôt (`jenga build`).

**Documentation.** Chaque type et chaque fonction publics portent un bloc `/** @brief @param @return @note */` dans
leur en-tête ; le format est contrôlé par `Tools/EnglishNaming/nk_doc_format.py check`. Les limites connues et les
passages périmés sont datés dans les `@note`. Au 30/12/2026, les membres, valeurs d'énumération et constantes des
en-têtes ont tous leur commentaire ; les champs des en-têtes de codecs portent une ligne `///<`.

**Exemple compilé.** `Docs/exemples/Runtime/NKMedia/exp_golomb.cpp` écrit des codes Exp-Golomb de H.264, les relit,
puis encapsule un RBSP en unité NAL Annex-B. Il est compilé, lié et exécuté avec la documentation ; sa sortie est
comparée à `exp_golomb.attendu` :

```text
octets ecrits : 7
ue lus : 0 1 2 7 255
se lus : 0 1 -1 5 -5
nal : 9 octets, en-tete 103, emulation inseree : oui
```

**Feuille de route.** `ROADMAP.md`, à côté, garde l'historique des briques ; l'état présent de chaque codec est dans
les `@note` de ses en-têtes.
