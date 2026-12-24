<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
# NKAudio : le son de Nkentseu

## En bref (24/12/2026)

**Rôle.** Tout le son du moteur, sans bibliothèque externe liée :

- les échantillons en mémoire (`NkAudioSample`, Float32 entrelacé) et leur chargement (`NkAudioLoader` : WAV, et les
  décodeurs internes MP3, Ogg Vorbis, FLAC, Opus du dossier `Codecs/`) ;
- la synthèse sans fichier (`NkAudioGenerator` : tons, bruits, balayages, accords, batterie, enveloppe ADSR, LFO) ;
- le montage hors temps réel (`NkAudioMixer` : mélange, fondus, mise bout à bout, normalisation) et l'analyse
  (`NkAudioAnalyzer` : crête, RMS, FFT, spectrogramme, tempo, hauteur) ;
- le moteur temps réel (`NkAudioEngine`) : un pool de voix, des bus (Master, SFX, Music, Voice, UI), la 3D (distance,
  Doppler, occlusion, HRTF), des effets (`NkAudioEffects.h`), et un dorsal par plateforme (`NkAudioBackends.h` : WASAPI,
  CoreAudio, ALSA, AAudio puis OpenSL ES, OHAudio, WebAudio, et un dorsal muet) ;
- la lecture en continu (`Streaming/`), la capture du micro (`NkAudioCapture.h`) et un débruiteur (`NkDenoiser.h`).

**Dépendances.** `NKPlatform`, `NKCore`, `NKMemory`, `NKContainers`, `NKLogger`, `NKThreading`, `NKFileSystem`,
`NKStream`, `NKMedia` (déclarées dans `NKAudio.jenga` par `nkentseudependson`), plus les bibliothèques système du dorsal
(Windows : ole32, winmm, avrt ; Android : OpenSLES ; Linux : asound ; HarmonyOS : ohaudio). Construction par Jenga
depuis la racine du dépôt. L'en-tête précompilé `pch/pch.h` fournit `<cmath>` et `<cstring>`.

**Noms.** Les noms du code sont en anglais, la documentation des en-têtes en français, au format des blocs
`/** @brief @param @return @note */` (relevé `nk_survey.py` : 299 déclarations publiques sur 299 documentées ;
`nk_doc_format.py check` : 299 sur 299 au format). Les types publics portent le préfixe `Nk` (`NkAudioEngine`,
`NkAudioSample`, `NkReverbEffect`...) et les valeurs d'énumération suivent `NK_<Type sans Nk>_<Mots>`
(`NkAudioFormat::NK_AudioFormat_WAV`, `NkVoiceState::NK_VoiceState_Playing` ; `nk_enum_values.py --check` : 111 sur 111).
Les tables du renommage, à rejouer dans l'ordre avec `nk_rename.py apply --table` par tout code qui appelle NKAudio hors
de ce dépôt : `Tools/EnglishNaming/tables/rename_NKAudio.tsv` (noms anglais), `rename_NKAudio_nk.tsv` (préfixe `Nk`),
`rename_NKAudio_enum.tsv` (valeurs d'énumération). Les messages du journal gardent leurs anciens mots.

**Exemple.** `Docs/exemples/Runtime/NKAudio/son_hors_ligne.cpp` : un la à 440 Hz synthétisé, sa crête, son RMS et sa
FFT, un accord normalisé puis fondu, une mise bout à bout, la reconnaissance d'un format par ses premiers octets. Il ne
passe ni par la carte son ni par un fil audio. Vérifié le 24/12/2026 : compilé avec les drapeaux du module sans
diagnostic (avec `-Wall -Wextra`, aucun dans l'exemple : les 5 avertissements viennent d'en-têtes de NKPlatform et
NKCore), lié aux bibliothèques
de `Build/Lib/Debug-Windows`, exécuté (code 0), sortie identique à `son_hors_ligne.attendu` ; si l'on change la crête
visée par `Normalize` (0,90 au lieu de 0,95), la sortie diffère. Rejoué le même jour après le préfixe `Nk` et les
valeurs d'énumération (NKAudio compilé depuis ses sources renommées, les autres modules liés depuis `Build/Lib`) : même
sortie, même contre-épreuve.

**Défauts connus** (relevés en documentant, écrits en `@note` dans les en-têtes, code non changé) :

- `NkAudioAnalyzer::DetectPitch` rend 475 Hz pour un la pur à 440 Hz (YIN s'arrête au premier retard sous le seuil) ;
- `NkAudioBus::ProcessChain` n'est jamais appelé par le moteur : un effet posé sur un bus est inaudible (passer par
  `NkAudioEngine::AddMasterEffect` ou `AddEffect`) ; le solo et le seuil du sidechain sont gardés sans effet ;
- `NkAudioLoader::LoadFromMemory` reconnaît l'AIFF sans le décoder (le flux `NkAiffStream` le lit) ;
- `NkAudioMixer::Crossfade` déborde si le fondu est plus long que le premier sample ;
- `NkAudioEngine::SetSourceDirection` est gardé mais jamais lu (aucun cône de directivité) ;
- `NkReverbEffect::Params::diffusion` n'est jamais lu ; le compresseur rend une réduction de gain positive, le limiteur
  une négative.

**Bibliothèque standard.** Restent des `std::` (à retirer dans un lot à part, cette refonte ne change aucun
comportement) : `Streaming/NkAudioStreamPlayer.h` et `.cpp` (fil, verrou, atomiques, horloge), `NkAudioBackends.h` (1),
et les tests (`NkAudioTests.cpp`, `TestAudioFormats.cpp`, `TestFLAC.cpp`, `TestMP3.cpp`, `TestStreaming.cpp`).

**Bancs.** `tests/` (les tests du module), et `tools/banc_webaudio.sh` (le pont WebAudio dans un Chrome sans écran ni son,
sur 127.0.0.1 ; `--contre-essai` doit rougir). La feuille de route est `ROADMAP.md`.
