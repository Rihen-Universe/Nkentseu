# NKAudio : Roadmap

Documentation du code (30/12/2026) : chaque déclaration publique des en-têtes
porte son bloc Doxygen ; le relevé du module rend 0 déclaration sans `@brief`.
Les 117 surcharges des neuf dorsaux renvoient à NkIAudioBackend par @copydetails.
Reste à faire : remettre les accents dans les commentaires écrits sans accents.

État actuel (mai 2026) : moteur audio AAA STL-free livré avec pool de 256 voix, mixage temps réel, spatialisation 3D + HRTF (mesuré et synthétique), buses hiérarchiques style FMOD/Wwise, sidechain/ducking, streaming via ring buffer, effets DSP (delay, reverb FDN, compressor, limiter, biquad, EQ 3-bandes, distortion, chorus), codecs WAV/MP3/OGG Vorbis/FLAC (MP3 = port complet minimp3 Layer 3), backends WASAPI/DirectSound/CoreAudio/ALSA/AAudio/OpenSL ES/WebAudio/Null.

> **Mise à jour du 2026-09-29** : la phrase de mai « Opus, capture micro et streaming incrémental restent absents » contredisait le reste de ce document ; voici l'état qu'il décrit lui-même :
> - **Opus : livré** (2026-07-12 / 07-22) `.opus` Ogg-Opus et Opus-dans-WebM, mono et stéréo, par le décodeur de NKMedia (tableau ci-dessous et § Opus). Multicanal > 2 refusé proprement.
> - **Capture micro : V1 livrée** (2026-07-09 / 07-10) `NkAudioCapture`, backends réels WASAPI, ALSA, AAudio, getUserMedia, OHAudio ; **CoreAudio non livré** (pas de chaîne Apple), permissions micro mobiles/Web encore à câbler, validation sur appareil à faire (§ Capture vocale).
> - **Streaming : partiel**, WAV et AIFF par blocs, conteneurs vidéo, `NkAudioStreamPlayer` (anneau + fil de travail) livrés ; FLAC/MP3/OGG sont encore décodés en entier en mémoire (lignes « Streaming réel FLAC/MP3/OGG » et « MP3 streaming incrémental + seek »).

---

## Synthèse

| Phase / Composant | Statut | Effort | Priorité |
|-------------------|--------|--------|----------|
| NkAudioEngine singleton (PIMPL, thread-safe) | Livré | - | - |
| Pool de voix lock-free (AUDIO_MAX_VOICES=256) | Livré | - | - |
| NkAudioHandle / NkVoiceParams / NkVoiceState | Livré | - | - |
| Crossfade musique (`PlayMusicCrossfade`) | Livré | - | - |
| RenderToBuffer (rendu offline) | Livré | - | - |
| NkAudioLoader (WAV, MP3, OGG, FLAC, SaveWAV) | Livré | - | - |
| Codec WAV (PCM int/float, mono/stéréo) | Livré | - | - |
| Codec OGG Vorbis (port stb_vorbis) | Livré | - | - |
| Codec FLAC (decode from-scratch) | Livré | - | - |
| Codec MP3 Layer 3 (decode) | Livré | - | - |
| Codec MP3 Layer 1 / Layer 2 | TODO | M | P3 |
| Codec MP3 streaming incrémental + seek | TODO | M | P2 |
| Codec AAC-LC (encodage) : demande de Rodolf du 2026-10-10, à faire plus tard | TODO | L | P2 |
| Codec Opus (.opus Ogg-Opus via NKMedia, validé vs ffmpeg) | Livré | - | - |
| Codec Opus : stéréo (SILK MS→LR + CELT mid/side + hybride), 2026-07-22 | Livré | - | - |
| Codec AIFF (`NkAiffStream`, streaming, PCM 8/16/24/32-bit) | Livré | - | - |
| Resampling LINEAR | Livré | - | - |
| Resampling SINC_4 / SINC_8 (Kaiser) | Livré | - | - |
| Channel conversion mono/stéréo/multi | Livré | - | - |
| NkAudioGenerator (tones, noise, chirp, drums) | Livré | - | - |
| ADSR + LFO | Livré | - | - |
| NkAudioMixer offline (mix, crossfade, normalize, fade, concat, reverse, insert) | Livré | - | - |
| NkAudioAnalyzer (RMS, peak, FFT, spectrogramme, BPM, pitch YIN) | Livré | - | - |
| Effects : Delay | Livré | - | - |
| Effects : Reverb FDN (Schroeder) | Livré | - | - |
| Effects : Compressor + Limiter brick-wall | Livré | - | - |
| Effects : NkBiquadFilter (LP, HP, BP, Notch, PeakEQ, Shelf, AllPass) | Livré | - | - |
| Effects : EQ 3 bandes | Livré | - | - |
| Effects : Distortion (Soft, Hard, Fuzz, Overdrive) | Livré | - | - |
| Effects : Chorus | Livré | - | - |
| Effects : Flanger, Phaser, Echo, Gate, Pitch shift, Time stretch, Tremolo, Vibrato, Autopan | TODO | M | P2 |
| Audio Buses hiérarchiques (Master, SFX, Music, Voice, UI) | Livré | - | - |
| Sidechain / ducking par bus | Livré | - | - |
| Mute / solo par bus | Livré | - | - |
| Audio 3D (positional, Doppler, attenuation, cone) | Livré | - | - |
| Occlusion + air absorption (lowpass) | Livré | - | - |
| HRTF dataset .nkhrtf (chargement) | Livré | - | - |
| HRTF synthétique (modèle sphérique ITD/ILD) | Livré | - | - |
| HRTF interpolation bilinéaire entre voisins | TODO | M | P3 |
| Streaming NkWavStream (lecture chunked) | Livré | - | - |
| Streaming NkMemoryStream (wrap NkAudioSample) | Livré | - | - |
| Streaming réel FLAC/MP3/OGG (pas full-decode) | Partiel | L | P2 |
| NkAudioStreamPlayer (ring buffer SPSC + worker thread + loop + crossfade) | Livré | - | - |
| Backend Null (test sans hw) | Livré | - | - |
| Backend WASAPI (Windows Vista+) | Livré | - | - |
| Backend DirectSound (XP/Vista legacy) | Livré | - | - |
| Backend CoreAudio (macOS/iOS) | Livré | - | - |
| Backend ALSA (Linux) | Livré | - | - |
| Backend PulseAudio (Linux haut niveau) | TODO | M | P3 |
| Backend AAudio (Android 8.0+) | Livré | - | - |
| Backend OpenSL ES (Android 4.0+ fallback) | Livré | - | - |
| Backend WebAudio (Emscripten via ScriptProcessor) | Livré | - | - |
| Backend WebAudio AudioWorklet (latence basse) | TODO | M | P3 |
| NkAudioBackendFactory + auto-register | Livré | - | - |
| Capture micro / input device (V1 livrée 2026-07-09 : WASAPI/ALSA/AAudio/Web/OHAudio ; CoreAudio et permissions mobiles manquent) | Partiel | M | P1 |
| Voice chat / VoIP (Opus + jitter buffer) | TODO | L | P3 |
| Convolution reverb (impulse responses) | TODO | L | P3 |
| Tests unitaires | Partiel | M | P2 |

Légende : Livré · Partiel · En cours · TODO · Abandonné

---

## Livré

### Phase 1 : Fondations et types
- API publique unique [NKAudio.h](src/NKAudio/NKAudio.h) (≈1450 lignes)
- Types : NkAudioSample, NkAudioHandle, NkAudioSource3D, NkAudioListener3D, NkVoiceParams, NkAdsrEnvelope, NkAudioEngineConfig
- Enums : NkAudioFormat, NkSampleFormat, NkAudioBackendType, NkWaveformType, NkAudioEffectType, NkVoiceState, NkAttenuationModel, NkResamplingQuality
- Zero STL en API publique (NkVector, NkFunction, NkAllocator)

### Phase 2 : Loader / Generator / Mixer / Analyzer offline
- `NkAudioLoader` : WAV natif, MP3, OGG, FLAC, SaveWAV, [NkAudioLoader.cpp](src/NKAudio/NkAudioLoader.cpp)
- Resampling Sinc (Kaiser-windowed) + linéaire, conversion canaux 1/2/4/6/8
- `NkAudioGenerator` : oscillateurs (sin, square, triangle, sawtooth, pulse), noises (white, pink Voss-McCartney), chirp, accords, ADSR, LFO, kick/snare/hihat
- `NkAudioMixer` : mix, crossfade, concatenate, normalize, fade in/out, gain, reverse, insert
- `NkAudioAnalyzer` : RMS, peak, FFT Cooley-Tukey, spectrogramme STFT, détection BPM autocorrélation, détection pitch YIN, band energies

### Phase 3 : Moteur temps réel
- `NkAudioEngine` singleton avec PIMPL : [NkAudioEngineCore.cpp](src/NKAudio/NkAudioEngineCore.cpp)
- Pool de 256 voix lock-free
- `Play`, `PlayProcedural` (callback synthèse temps réel)
- Contrôle voix : Stop/Pause/Resume avec fade-out, Set/GetVolume/Pitch/Pan/Looping/PlaybackPosition
- StopAll / PauseAll / ResumeAll
- `RenderToBuffer` pour rendu offline (capture WAV, tests)

### Phase 4 : Audio 3D + HRTF
- Spatialisation 3D : position, vélocité, direction, cone, Doppler, atténuation (none, inverse, linear, exponential)
- Occlusion + air absorption (lowpass dynamique selon distance)
- Listener 3D avec orientation forward/up
- HRTF : dataset binaire .nkhrtf (magic NKHR + sample rate + grid azimut/elevation + HRIR float32)
- HRTF synthétique sphérique (ITD + ILD + head shadow) : aucune dépendance externe
- API : `LoadHrtfDataset`, `GenerateSyntheticHrtf`, `UnloadHrtfDataset`, `SetSourceHRTF`

### Phase 5 : Buses hiérarchiques + sidechain
- `NkAudioBus` (Master -> SFX/Music/Voice/UI par défaut) : [NkAudioBus.h](src/NKAudio/NkAudioBus.h)
- Volume effectif cascadé (voix * bus * parent * master)
- Mute / solo par bus
- Chaîne d'effets DSP par bus (MAX_EFFECTS=8)
- Sidechain ducking (musique baissée quand voice joue)
- `PlayMusicCrossfade` : transition musicale automatique
- Limiter brick-wall auto sur Master (anti-clipping)

### Phase 6 : Effets DSP (`NkAudioEffects.h/cpp`)
- Delay stéréo avec feedback
- Reverb FDN Schroeder (8 combs + 4 allpass, pre-delay, damping, diffusion)
- Compressor (RMS detection, soft/hard knee)
- Limiter brick-wall (attack 0.1ms, threshold paramétrable)
- NkBiquadFilter polyvalent (low/high/band-pass, notch, peak EQ, low/high shelf, all-pass)
- EQ 3 bandes (low shelf + mid peak + high shelf)
- Distortion (Soft/Hard/Fuzz/Overdrive avec tanh + clamp)
- Chorus (délai modulé LFO)

### Phase 7 : Codecs audio
- **Opus (.opus / Ogg-Opus, 2026-07-12)** : `NkOpusCodec` (Codecs/Opus/), fine
  couche au-dessus du décodeur Opus from-scratch de **NKMedia**
  (`media::NkOpusFile` : demux Ogg + OpusHead pre-skip/gain + SILK/CELT →
  PCM int16 48 kHz), converti en NkAudioSample float32. Auto-détection dans
  `NkAudioLoader::DetectFormat` (page Ogg « OpusHead » → OPUS, sinon OGG Vorbis).
  **Validé vs ffmpeg** : SILK corr 0.999985, CELT corr 0.965 (résidu d'échelle
  CELT connu côté NKMedia). V1 : mono ; stéréo et mode hybride refusés
  proprement. Test manuel : `NkMicRecord --decode in.opus out.wav`.
  NB : NKAudio dépend désormais de NKMedia, les exécutables qui linkent
  NKAudio doivent linker NKMedia (fait pour les 10 apps du dépôt).
- WAV : PCM int8/16/24/32, float32/64, mono/stéréo/multi
- OGG Vorbis : port stb_vorbis (multi-canal jusqu'à 8, VBR, floor type 1, residue 0/1/2)
- FLAC : décodeur from-scratch complet (CONSTANT/VERBATIM/FIXED/LPC subframes, Rice partitioning, decorrelation stereo joint, CRC8/CRC16)
- MP3 Layer 3 : décodeur complet (port minimp3 CC0 en style Nkentseu), header parser MPEG-1/2, skip ID3v1+v2, bit reservoir cross-frame, tables Huffman complètes (kHuffTabs ~1842 entrées + count1 tab32/33), power-law dequantization, scalefactors decode, joint stereo (mid/side + intensity), IMDCT 12/36 + window switching, polyphase synthesis QMF (DCT-II 32-pts + filterbank 512-tap), sortie float32 normalisée [-1, +1], [NkMP3Codec.cpp](src/NKAudio/Codecs/MP3/NkMP3Codec.cpp) (1254 lignes, sans SIMD, sans dépendance externe)

### Phase 8 : Streaming
- `NkIAudioStream` (pull-based : ReadFrames, Seek, IsEOF), [NkAudioStream.h](src/NKAudio/Streaming/NkAudioStream.h)
- `NkWavStream` : streaming chunked depuis fichier (faible RAM)
- **`NkAiffStream` (2026-07-21)** : streaming chunked depuis fichier, miroir de `NkWavStream` en
  big-endian (entête `FORM…AIFF` IFF, chunk `COMM` avec `sampleRate` en flottant étendu IEEE
  80-bit décodé sans `<math.h>`, chunk `SSND`). PCM 8/16/24/32-bit : ⚠️ le 8-bit AIFF est **signé**
  (le 8-bit WAV est non signé). AIFC (compressé) refusé proprement. Câblé dans `OpenAudioStream`
  (`.aiff`/`.aif`). Validé vs ffmpeg (conversion commune 16-bit) : **maxdiff=1** sur tous les
  échantillons (8/16/24-bit, mono/stéréo), cohérent avec la précision du reste du pipeline float32.
- `NkMemoryStream` : wrap d'un NkAudioSample (FLAC/MP3/OGG en RAM)
- `NkContainerAudioStream` : piste audio d'un CONTENEUR VIDÉO décodée par paquets à la
  demande (RAM bornée) : AAC-LC (MP4/MOV/3GP…), PCM twos/sowt/lpcm, et
  **Opus-dans-WebM (2026-07-22)** : paquets Opus BRUTS des SimpleBlocks →
  `NkOpusDecoder` (NKMedia, 48 kHz natif), pre-skip lu dans l'OpusHead du
  CodecPrivate (RFC 7845, uint16 LE offset 10, repli 312) et consommé sur les premières
  trames. **STÉRÉO géré (2026-07-22)** : le décodeur Opus NKMedia décode les 3 modes en
  stéréo (SILK MS→LR, CELT mid/side/intensity/dual, hybride) : validé **corr 1.000000
  lag 0 vs ffmpeg sur les DEUX canaux** d'un .webm VP8+Opus stéréo (384648/384648
  frames), lecture bout-en-bout NkVideoPlayer image+son ; mono non régressé
  (corr 1.000000). Limites : Opus multicanal >2 refusé proprement ; `DiscardPadding`
  fin de flux non géré (~13 ms de queue).
- `NkAudioStreamPlayer` : ring buffer SPSC + thread worker + loop + crossfade EOF

### Phase 9 : Backends natifs
- Null (thread tick simulé pour tests) : toutes plateformes
- WASAPI exclusif + DirectSound legacy (Windows)
- CoreAudio (macOS / iOS)
- ALSA (Linux)
- AAudio (Android 8+) + OpenSL ES (fallback Android 4.0+)
- WebAudio via Emscripten ScriptProcessorNode
- Enregistrement explicite via `EnsureBackendsRegistered()` (résiste au stripping des static initializers en lib statique)

---

## En cours / TODO immédiat

### Capture vocale / entrée micro : MULTIPLATEFORME (priorité)
- État : **🔶 V1 LIVRÉE (2026-07-09)** `NkAudioCapture` (`NkAudioCapture.{h,cpp}`, namespace `audio`).
  API : `EnumerateDevices()`, `Open(NkCaptureConfig)`, `Start()/Stop()`, **pull** `Read(out, maxFrames)` +
  `Available()` via **ring buffer SPSC lock-free** (NkAtomic), **push** `SetCallback(OnAudioIn)`, format
  Float32 interleaved (down/up-mix vers le nb de canaux voulu). Backends : **WASAPI capture RÉEL** (Windows :
  `IMMDeviceEnumerator`→`eCapture`→`IAudioClient` SHARED→`IAudioCaptureClient`, thread `CreateThread`,
  conversion f32/i16 + silence) + **ALSA capture RÉEL (2026-07-10)** (Linux : `snd_pcm_open` SND_PCM_STREAM_CAPTURE,
  FLOAT_LE interleaved, thread pthread `snd_pcm_readi`→ring + callback, `snd_pcm_recover` sur XRUN : miroir du
  backend de lecture)
  + **AAudio capture RÉEL (Android, 2026-07-10)** (dlopen `libaaudio.so`, `setDirection(INPUT)`, data callback →
  ring : miroir du backend de lecture ; **cross-compilé `--platform android` OK**)
  + **getUserMedia capture RÉEL (Web, 2026-07-10)** (EM_JS : `navigator.mediaDevices.getUserMedia` +
  `ScriptProcessorNode.onaudioprocess` → `NkWebMicPush` C → ring ; **cross-compilé `--platform web` OK**)
  + **OHAudio capture RÉEL (HarmonyOS, 2026-07-10)** (`OH_AudioCapturer`, format F32LE,
  `SetCapturerReadDataCallback` → ring ; link `libohaudio` ; **cross-compilé `--platform harmonyos` OK**)
  + **Null** (macOS/iOS uniquement). Validé : build 12/12 Windows + cross-compile Android/Web/HarmonyOS +
  **self-test headless du ring buffer OK** (write/read/wrap/overflow, `NkAnimPhysTest` 6/6).
  **Outil de test livré** : `NkMicRecord` (`Applications/NkMicRecord/`), enregistre N s du micro → **WAV 16-bit PCM**
  (encodeur WAV inline via `NkFile::WriteAllBytes`) : `NkMicRecord.exe [secondes] [sortie.wav] [--raw]`. Applique
  par défaut le **débruitage + normalisation** (voir ci-dessous) et affiche la crête avant/après (dBFS).
- **🔶 Débruitage + normalisation (2026-07-10)** `NkDenoiser` (`NkDenoiser.{h,cpp}`, from-scratch zero-STL,
  offline). Chaîne : **passe-haut** (DC blocker) → **débruitage spectral** (STFT Hann 50% overlap-add, **FFT
  radix-2 maison**, profil de bruit estimé sur le début, **gain de Wiener par bin lissé en fréquence 3-taps +
  en temps** → pas de « musical noise » ni d'amplification du plancher) → **noise gate** (enveloppe
  attack/release) → **normalisation crête** (auto-gain vers une cible dBFS = corrige « volume trop bas »).
  `Process(interleaved, frames, channels, sampleRate, out, opt)` par canal. Validé HEADLESS
  (`NkAnimPhysTest` → **NkDenoiser OK** : round-trip STFT identité exact, plancher de bruit ↓, sinus préservé,
  auto-gain remonte un signal faible). ⏳ Reste (V2) : mode temps réel (par blocs, latence bornée), VAD, AGC
  dynamique, dé-réverbération.
  ⏳ Reste : **CoreAudio** (macOS/iOS, patron = AudioUnit input, EnableIO bus 1 + AudioUnitRender) : seul backend
  non livré (pas de toolchain Apple sur cette machine). Validation micro RÉELLE (Android/Web/Harmony sur device,
  desktop via `NkMicRecord`) à faire par Rihen. Permissions runtime mobile (micro) / Web (getUserMedia) à câbler.
- (spec initiale ci-dessous, conservée)
- État initial : **absent**, le moteur ne faisait que de la sortie (output).
- Nécessaire pour : **enregistrement de la voix**, voice chat, reconnaissance/commande vocale,
  analyse temps réel, échantillonneur, et (lien IA) **capture de corpus audio pour NKAI** (dataset
  voix, futur TTS/ASR from-scratch).
- API cible (miroir de l'output, STL-free) : `NkAudioCapture` `EnumerateInputDevices()`,
  `Open(deviceId, sampleRate, channels, format)`, `Start()/Stop()`, callback `OnAudioIn(const float*,
  frames, channels)` **ou** pull `Read(buffer, frames)` via ring buffer ; `SaveWAV`/encodage direct.
- Backends natifs par plateforme (aligner sur les backends output existants) :
  - Windows : **WASAPI capture** (`IAudioClient` en mode capture, `AUDCLNT_SHAREMODE_SHARED`) ; fallback DirectSound capture.
  - Linux : **ALSA** (`snd_pcm_open` en `SND_PCM_STREAM_CAPTURE`) ; option PulseAudio/PipeWire source.
  - macOS : **CoreAudio / AudioUnit** (AUHAL input) ou AVAudioEngine inputNode.
  - Android : **AAudio** (`AAUDIO_DIRECTION_INPUT`) ou OpenSL ES recorder ; permission `RECORD_AUDIO`.
  - iOS : **AudioUnit RemoteIO** / AVAudioSession `record` ; permission micro (Info.plist).
  - Web : **getUserMedia + WebAudio** (`MediaStreamAudioSourceNode` + `ScriptProcessor`/AudioWorklet).
  - HarmonyOS : **OHAudio** capture (`OH_AudioCapturer`) ; permission `ohos.permission.MICROPHONE`.
  - Null : backend factice (silence) pour les plateformes sans capture.
- Notes : gérer permissions runtime (mobile/Web/Harmony), latence/format négocié par device,
  résampling vers le taux moteur via le resampler existant (LINEAR/SINC déjà livrés), niveau/gain +
  détection d'activité vocale (VAD) réutilisant `NkAudioAnalyzer` (RMS/pitch YIN déjà présents).

### Streaming réel FLAC/MP3/OGG
- Actuellement : décodage complet en RAM puis NkMemoryStream
- À faire : décodeurs incrémentaux (frame-by-frame) pour faible empreinte sur longs fichiers

---

## À venir / À ajouter (futur proche)

### Effets DSP manquants
- Flanger (chorus court + feedback)
- Phaser (all-pass cascade)
- Echo multi-tap explicite (distinct du Delay)
- Noise gate
- Pitch shift overlap-add
- Time stretch phase vocoder
- Tremolo, Vibrato, Autopan
- Convolution reverb (FFT par blocs avec impulse response WAV)

### Codecs audio supplémentaires
- Opus (codec moderne streaming, VoIP) : déjà dans `NkAudioFormat::NK_AudioFormat_Opus` mais non implémenté
- AIFF (Apple Audio Interchange Format)
- Format Nkentseu compact pour SFX (header + PCM compressé ADPCM ?)

### Encodeur AAC-LC : à faire plus tard (demande de Rodolf, 2026-10-10)
- **Pourquoi** : aucun module de Nkentseu n'encode l'AAC. NKAudio décode le MP3 et NKMedia décode l'AAC, mais une vidéo MP4 pour Instagram ou TikTok exige une piste AAC, et le direct RTMP de NKCode aussi. Aujourd'hui, la vidéo de NKCode 1.3.0 a son image encodée par NKMedia et son son encodé par un ffmpeg trouvé sur la machine : c'est le seul outil tiers de la chaîne.
- **Ce qu'il faut** : de l'AAC-LC en 44,1 et 48 kHz, mono et stéréo, à débit constant (128 à 192 kb/s). Il faut aussi une MDCT 1024/128 (blocs longs et courts), un modèle psychoacoustique simple, la quantification, le codage Huffman et le TNS en option. La sortie se fait en ADTS (fichier et flux) et en trames brutes avec leur `AudioSpecificConfig` pour la boîte `esds` du MP4.
- **Qui l'utilise** : le multiplexeur MP4 de NKMedia (`NKMediaTest --encoder-mp4` avec une piste son), puis le direct (`NkLive.h` dans NKCode, `NkFamilyLive.h` dans le kit).
- **Le témoin** : on encode, puis on décode avec notre `NkAacDecoder` ET avec un décodeur qui n'est pas le nôtre (Media Foundation sous Windows, ffmpeg là où il existe). On mesure le rapport signal/bruit contre la source. Contre-épreuve : un défaut volontaire dans la quantification doit faire chuter la mesure des deux décodeurs.
- Voir aussi le point 6 du plan H.264 dans `Kernel/Runtime/NKMedia/ROADMAP.md`.

### Extensions MP3
- **Layer 1 et Layer 2** : actuellement skippés silencieusement (`HdrGetLayer == 1` ne traite que Layer 3). Rare en pratique (Layer 3 = 99% des MP3), P3.
- **Streaming MP3 incrémental** : `Decode` charge le buffer complet en RAM. Refactor en `NkIAudioStream` chunk-by-chunk pour gros fichiers (>100 MB), P2.
- **Seek API** : `SeekToFrame(idx)` / `SeekToTime(ms)`. Implique un scan préalable (table d'index frames) ou une table VBR (XING/VBRI header), P2.
- **Chemin SIMD** : branches SSE/NEON de minimp3 retirées au portage. Réintroduire via NKMath SIMD si profile montre que polyphase synthesis est un hotspot, P3.
- **Path float32 direct** : Mp3dScalePcm clippe en int16 avant normalisation. Path float32 pur éviterait la perte de précision, P3.

### Backends supplémentaires
- PulseAudio (Linux haut niveau, alternative ALSA)
- WebAudio AudioWorklet (latence ~5ms vs 80ms ScriptProcessor, nécessite COOP/COEP)

### HRTF avancé
- Interpolation bilinéaire entre HRIR voisins (actuellement nearest-neighbor)
- Importeur datasets MIT KEMAR / CIPIC / SADIE -> .nkhrtf
- Personnalisation HRTF par taille de tête / forme d'oreille

### Voice chat / réseau
- Opus encode/decode pour transport bas débit
- Jitter buffer adaptatif
- Echo cancellation (AEC)
- Noise suppression (RNNoise ou équivalent)

### Tests
- 5 fichiers de test existants : [NkAudioTests.cpp](tests/NkAudioTests.cpp), TestStreaming, TestMP3, TestFLAC, TestAudioFormats
- Manquent : tests effets DSP, tests sidechain, tests HRTF (vérification ITD/ILD), benchmarks latence backend

---

## Bugs / quirks connus
- MP3 : ne décode que Layer 3. Un fichier Layer 1/2 produit `NkAudioSample` vide silencieusement.
- MP3 : trois bugs critiques de portage ont été fixés dans le code (commentaires `BUG CRITIQUE precedemment` dans [NkMP3Codec.cpp](src/NKAudio/Codecs/MP3/NkMP3Codec.cpp) `kMaxScfi`, `HdrGetMySampleRate`, `L3LdexpQ2`). Tout MP3 décodé avant ces fixes était bruité.
- HRTF synthétique : moins précis qu'un dataset mesuré (MIT KEMAR), suffit pour MVP
- WebAudio : latence élevée (~80ms) faute d'AudioWorklet
- OpenSL ES Android : format int16 uniquement, conversion float32 -> int16 dans le callback
- ✅ **CORRIGÉ (2026-07-21)** : `NkAudioDemo::RunDirectPullTest`/`RunStreamingTest` faisaient
  `delete stream;` (CRT brut) sur un `NkIAudioStream*` alloué par `OpenAudioStream` via
  `memory::NkGetDefaultAllocator().New<T>()` mélange allocateur custom/CRT, **heap corruption
  différée** (crash `c0000374` seulement à la toute fin du process, invisible sans `gdb` trouvé
  en testant `NkAiffStream`, mais préexistant et affectait TOUS les chemins passant par ce harnais).
  Fix : `memory::NkGetDefaultAllocator().Delete(stream)`, conforme à la règle dure NKMemory.

---

## Dépendances
- **Couches en dessous (utilisées)** : NKCore (types, atomics, plateforme), NKMemory (NkAllocator), NKContainers (NkVector, NkFunction), NKFileSystem (NkFile pour streaming + AAssetManager Android), NKPlatform (macros API + détection OS)
- **Modules au-dessus qui en dépendent** : NKEngine (gameplay sons), NKUI (sons d'interface), NKScript (API audio scriptable), runtime jeu / sandbox audio
