---
titre: Migration de NKAudio : anciens et nouveaux noms
resume: Les anciens noms de NKAudio et leurs noms anglais, tirés des tables de renommage.
ordre: 91
versions: dev
cles: migration renommage anciens noms nouveaux noms anglais énumérations en-têtes nkaudio
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

Le guide complet et la méthode : [Passer aux noms anglais](@/guides/migration-noms-anglais).

## Les noms

| Ancien nom | Nouveau nom | Genre |
|---|---|---|
| `audio::AiffStream` | `audio::NkAiffStream` | classe |
| `audio::AlsaAudioBackend` | `audio::NkAlsaAudioBackend` | classe |
| `audio::AudioAnalyzer` | `audio::NkAudioAnalyzer` | classe |
| `audio::AudioBackendFactory` | `audio::NkAudioBackendFactory` | classe |
| `audio::AudioEngine` | `audio::NkAudioEngine` | classe |
| `audio::AudioGenerator` | `audio::NkAudioGenerator` | classe |
| `audio::AudioLoader` | `audio::NkAudioLoader` | classe |
| `audio::AudioMixer` | `audio::NkAudioMixer` | classe |
| `audio::AudioStreamPlayer` | `audio::NkAudioStreamPlayer` | classe |
| `audio::BiquadFilter` | `audio::NkBiquadFilter` | classe |
| `audio::ChorusEffect` | `audio::NkChorusEffect` | classe |
| `audio::CompressorEffect` | `audio::NkCompressorEffect` | classe |
| `audio::ContainerAudioStream` | `audio::NkContainerAudioStream` | classe |
| `audio::CoreAudioBackend` | `audio::NkCoreAudioBackend` | classe |
| `audio::DelayEffect` | `audio::NkDelayEffect` | classe |
| `audio::DirectSoundAudioBackend` | `audio::NkDirectSoundAudioBackend` | classe |
| `audio::DistortionEffect` | `audio::NkDistortionEffect` | classe |
| `audio::Eq3BandEffect` | `audio::NkEq3BandEffect` | classe |
| `audio::IAudioBackend` | `audio::NkIAudioBackend` | classe |
| `audio::IAudioEffect` | `audio::NkIAudioEffect` | classe |
| `audio::IAudioStream` | `audio::NkIAudioStream` | classe |
| `audio::LimiterEffect` | `audio::NkLimiterEffect` | classe |
| `audio::MemoryStream` | `audio::NkMemoryStream` | classe |
| `audio::NullAudioBackend` | `audio::NkNullAudioBackend` | classe |
| `audio::OHAudioBackend` | `audio::NkOHAudioBackend` | classe |
| `audio::OpenSLESAudioBackend` | `audio::NkOpenSLESAudioBackend` | classe |
| `audio::ReverbEffect` | `audio::NkReverbEffect` | classe |
| `audio::WasapiAudioBackend` | `audio::NkWasapiAudioBackend` | classe |
| `audio::WavStream` | `audio::NkWavStream` | classe |
| `audio::WebAudioBackend` | `audio::NkWebAudioBackend` | classe |
| `audio::AdsrEnvelope` | `audio::NkAdsrEnvelope` | structure |
| `audio::AudioEngineConfig` | `audio::NkAudioEngineConfig` | structure |
| `audio::AudioHandle` | `audio::NkAudioHandle` | structure |
| `audio::AudioListener3D` | `audio::NkAudioListener3D` | structure |
| `audio::AudioSample` | `audio::NkAudioSample` | structure |
| `audio::AudioSource3D` | `audio::NkAudioSource3D` | structure |
| `audio::BackendEntry` | `audio::NkBackendEntry` | structure |
| `audio::FftResult` | `audio::NkFftResult` | structure |
| `audio::FLACBitReader` | `audio::NkFLACBitReader` | structure |
| `audio::SpatialResult` | `audio::NkSpatialResult` | structure |
| `audio::StreamInfo` | `audio::NkStreamInfo` | structure |
| `audio::Voice` | `audio::NkEngineVoice` | structure |
| `audio::VoiceParams` | `audio::NkVoiceParams` | structure |
| `audio::AttenuationModel` | `audio::NkAttenuationModel` | énumération |
| `audio::AudioBackendType` | `audio::NkAudioBackendType` | énumération |
| `audio::AudioEffectType` | `audio::NkAudioEffectType` | énumération |
| `audio::AudioFormat` | `audio::NkAudioFormat` | énumération |
| `audio::FLACMetaBlockType` | `audio::NkFLACMetaBlockType` | énumération |
| `audio::ResamplingQuality` | `audio::NkResamplingQuality` | énumération |
| `audio::SampleFormat` | `audio::NkSampleFormat` | énumération |
| `audio::VoiceState` | `audio::NkVoiceState` | énumération |
| `audio::WaveformType` | `audio::NkWaveformType` | énumération |
| `audio::AttenuationModel::EXPONENTIAL` | `audio::NkAttenuationModel::NK_AttenuationModel_Exponential` | valeur d'énumération |
| `audio::AttenuationModel::INVERSE` | `audio::NkAttenuationModel::NK_AttenuationModel_Inverse` | valeur d'énumération |
| `audio::AttenuationModel::LINEAR` | `audio::NkAttenuationModel::NK_AttenuationModel_Linear` | valeur d'énumération |
| `audio::AttenuationModel::NONE` | `audio::NkAttenuationModel::NK_AttenuationModel_None` | valeur d'énumération |
| `audio::AudioBackendType::AAUDIO` | `audio::NkAudioBackendType::NK_AudioBackendType_Aaudio` | valeur d'énumération |
| `audio::AudioBackendType::ALSA` | `audio::NkAudioBackendType::NK_AudioBackendType_Alsa` | valeur d'énumération |
| `audio::AudioBackendType::AUTO` | `audio::NkAudioBackendType::NK_AudioBackendType_Auto` | valeur d'énumération |
| `audio::AudioBackendType::CORE_AUDIO` | `audio::NkAudioBackendType::NK_AudioBackendType_Core_Audio` | valeur d'énumération |
| `audio::AudioBackendType::CUSTOM` | `audio::NkAudioBackendType::NK_AudioBackendType_Custom` | valeur d'énumération |
| `audio::AudioBackendType::DIRECTSOUND` | `audio::NkAudioBackendType::NK_AudioBackendType_Direct_Sound` | valeur d'énumération |
| `audio::AudioBackendType::NULL_OUTPUT` | `audio::NkAudioBackendType::NK_AudioBackendType_Null_Output` | valeur d'énumération |
| `audio::AudioBackendType::OPEN_SL_ES` | `audio::NkAudioBackendType::NK_AudioBackendType_Open_Sl_ES` | valeur d'énumération |
| `audio::AudioBackendType::PULSE_AUDIO` | `audio::NkAudioBackendType::NK_AudioBackendType_Pulse_Audio` | valeur d'énumération |
| `audio::AudioBackendType::WASAPI` | `audio::NkAudioBackendType::NK_AudioBackendType_Wasapi` | valeur d'énumération |
| `audio::AudioBackendType::WEB_AUDIO` | `audio::NkAudioBackendType::NK_AudioBackendType_Web_Audio` | valeur d'énumération |
| `audio::AudioEffectType::AUTOPAN` | `audio::NkAudioEffectType::NK_AudioEffectType_Autopan` | valeur d'énumération |
| `audio::AudioEffectType::BAND_PASS` | `audio::NkAudioEffectType::NK_AudioEffectType_Band_Pass` | valeur d'énumération |
| `audio::AudioEffectType::CHORUS` | `audio::NkAudioEffectType::NK_AudioEffectType_Chorus` | valeur d'énumération |
| `audio::AudioEffectType::COMPRESSOR` | `audio::NkAudioEffectType::NK_AudioEffectType_Compressor` | valeur d'énumération |
| `audio::AudioEffectType::DELAY` | `audio::NkAudioEffectType::NK_AudioEffectType_Delay` | valeur d'énumération |
| `audio::AudioEffectType::DISTORTION` | `audio::NkAudioEffectType::NK_AudioEffectType_Distortion` | valeur d'énumération |
| `audio::AudioEffectType::ECHO` | `audio::NkAudioEffectType::NK_AudioEffectType_Echo` | valeur d'énumération |
| `audio::AudioEffectType::EQ_3BAND` | `audio::NkAudioEffectType::NK_AudioEffectType_Eq_3_Band` | valeur d'énumération |
| `audio::AudioEffectType::EQ_PARAMETRIC` | `audio::NkAudioEffectType::NK_AudioEffectType_Eq_Parametric` | valeur d'énumération |
| `audio::AudioEffectType::FLANGER` | `audio::NkAudioEffectType::NK_AudioEffectType_Flanger` | valeur d'énumération |
| `audio::AudioEffectType::GATE` | `audio::NkAudioEffectType::NK_AudioEffectType_Gate` | valeur d'énumération |
| `audio::AudioEffectType::HIGH_PASS` | `audio::NkAudioEffectType::NK_AudioEffectType_High_Pass` | valeur d'énumération |
| `audio::AudioEffectType::LIMITER` | `audio::NkAudioEffectType::NK_AudioEffectType_Limiter` | valeur d'énumération |
| `audio::AudioEffectType::LOW_PASS` | `audio::NkAudioEffectType::NK_AudioEffectType_Low_Pass` | valeur d'énumération |
| `audio::AudioEffectType::NONE` | `audio::NkAudioEffectType::NK_AudioEffectType_None` | valeur d'énumération |
| `audio::AudioEffectType::NOTCH` | `audio::NkAudioEffectType::NK_AudioEffectType_Notch` | valeur d'énumération |
| `audio::AudioEffectType::PHASER` | `audio::NkAudioEffectType::NK_AudioEffectType_Phaser` | valeur d'énumération |
| `audio::AudioEffectType::PITCH_SHIFT` | `audio::NkAudioEffectType::NK_AudioEffectType_Pitch_Shift` | valeur d'énumération |
| `audio::AudioEffectType::REVERB` | `audio::NkAudioEffectType::NK_AudioEffectType_Reverb` | valeur d'énumération |
| `audio::AudioEffectType::TIME_STRETCH` | `audio::NkAudioEffectType::NK_AudioEffectType_Time_Stretch` | valeur d'énumération |
| `audio::AudioEffectType::TREMOLO` | `audio::NkAudioEffectType::NK_AudioEffectType_Tremolo` | valeur d'énumération |
| `audio::AudioEffectType::VIBRATO` | `audio::NkAudioEffectType::NK_AudioEffectType_Vibrato` | valeur d'énumération |
| `audio::AudioFormat::AIFF` | `audio::NkAudioFormat::NK_AudioFormat_Aiff` | valeur d'énumération |
| `audio::AudioFormat::FLAC` | `audio::NkAudioFormat::NK_AudioFormat_FLAC` | valeur d'énumération |
| `audio::AudioFormat::MP3` | `audio::NkAudioFormat::NK_AudioFormat_MP3` | valeur d'énumération |
| `audio::AudioFormat::OGG` | `audio::NkAudioFormat::NK_AudioFormat_OGG` | valeur d'énumération |
| `audio::AudioFormat::OPUS` | `audio::NkAudioFormat::NK_AudioFormat_Opus` | valeur d'énumération |
| `audio::AudioFormat::RAW` | `audio::NkAudioFormat::NK_AudioFormat_Raw` | valeur d'énumération |
| `audio::AudioFormat::UNKNOWN` | `audio::NkAudioFormat::NK_AudioFormat_Unknown` | valeur d'énumération |
| `audio::AudioFormat::WAV` | `audio::NkAudioFormat::NK_AudioFormat_WAV` | valeur d'énumération |
| `audio::BiquadFilter::FilterType::ALL_PASS` | `audio::NkBiquadFilter::FilterType::NK_FilterType_All_Pass` | valeur d'énumération |
| `audio::BiquadFilter::FilterType::BAND_PASS` | `audio::NkBiquadFilter::FilterType::NK_FilterType_Band_Pass` | valeur d'énumération |
| `audio::BiquadFilter::FilterType::HIGH_PASS` | `audio::NkBiquadFilter::FilterType::NK_FilterType_High_Pass` | valeur d'énumération |
| `audio::BiquadFilter::FilterType::HIGH_SHELF` | `audio::NkBiquadFilter::FilterType::NK_FilterType_High_Shelf` | valeur d'énumération |
| `audio::BiquadFilter::FilterType::LOW_PASS` | `audio::NkBiquadFilter::FilterType::NK_FilterType_Low_Pass` | valeur d'énumération |
| `audio::BiquadFilter::FilterType::LOW_SHELF` | `audio::NkBiquadFilter::FilterType::NK_FilterType_Low_Shelf` | valeur d'énumération |
| `audio::BiquadFilter::FilterType::NOTCH` | `audio::NkBiquadFilter::FilterType::NK_FilterType_Notch` | valeur d'énumération |
| `audio::BiquadFilter::FilterType::PEAK_EQ` | `audio::NkBiquadFilter::FilterType::NK_FilterType_Peak_Eq` | valeur d'énumération |
| `audio::ContainerAudioStream::Codec::AAC` | `audio::NkContainerAudioStream::Codec::NK_Codec_Aac` | valeur d'énumération |
| `audio::ContainerAudioStream::Codec::OPUS` | `audio::NkContainerAudioStream::Codec::NK_Codec_Opus` | valeur d'énumération |
| `audio::ContainerAudioStream::Codec::PCM` | `audio::NkContainerAudioStream::Codec::NK_Codec_PCM` | valeur d'énumération |
| `audio::DistortionEffect::DistortionType::FUZZ` | `audio::NkDistortionEffect::DistortionType::NK_DistortionType_Fuzz` | valeur d'énumération |
| `audio::DistortionEffect::DistortionType::HARD` | `audio::NkDistortionEffect::DistortionType::NK_DistortionType_Hard` | valeur d'énumération |
| `audio::DistortionEffect::DistortionType::OVERDRIVE` | `audio::NkDistortionEffect::DistortionType::NK_DistortionType_Overdrive` | valeur d'énumération |
| `audio::DistortionEffect::DistortionType::SOFT` | `audio::NkDistortionEffect::DistortionType::NK_DistortionType_Soft` | valeur d'énumération |
| `audio::ResamplingQuality::LINEAR` | `audio::NkResamplingQuality::NK_ResamplingQuality_Linear` | valeur d'énumération |
| `audio::ResamplingQuality::SINC_4` | `audio::NkResamplingQuality::NK_ResamplingQuality_Sinc_4` | valeur d'énumération |
| `audio::ResamplingQuality::SINC_8` | `audio::NkResamplingQuality::NK_ResamplingQuality_Sinc_8` | valeur d'énumération |
| `audio::SampleFormat::FLOAT_32` | `audio::NkSampleFormat::NK_SampleFormat_Float_32` | valeur d'énumération |
| `audio::SampleFormat::FLOAT_64` | `audio::NkSampleFormat::NK_SampleFormat_Float_64` | valeur d'énumération |
| `audio::SampleFormat::INT_16` | `audio::NkSampleFormat::NK_SampleFormat_Int_16` | valeur d'énumération |
| `audio::SampleFormat::INT_24` | `audio::NkSampleFormat::NK_SampleFormat_Int_24` | valeur d'énumération |
| `audio::SampleFormat::INT_32` | `audio::NkSampleFormat::NK_SampleFormat_Int_32` | valeur d'énumération |
| `audio::SampleFormat::INT_8` | `audio::NkSampleFormat::NK_SampleFormat_Int_8` | valeur d'énumération |
| `audio::SampleFormat::UNKNOWN` | `audio::NkSampleFormat::NK_SampleFormat_Unknown` | valeur d'énumération |
| `audio::VoiceState::FINISHED` | `audio::NkVoiceState::NK_VoiceState_Finished` | valeur d'énumération |
| `audio::VoiceState::FREE` | `audio::NkVoiceState::NK_VoiceState_Free` | valeur d'énumération |
| `audio::VoiceState::PAUSED` | `audio::NkVoiceState::NK_VoiceState_Paused` | valeur d'énumération |
| `audio::VoiceState::PLAYING` | `audio::NkVoiceState::NK_VoiceState_Playing` | valeur d'énumération |
| `audio::VoiceState::STOPPING` | `audio::NkVoiceState::NK_VoiceState_Stopping` | valeur d'énumération |
| `audio::WaveformType::NOISE_PINK` | `audio::NkWaveformType::NK_WaveformType_Noise_Pink` | valeur d'énumération |
| `audio::WaveformType::NOISE_WHITE` | `audio::NkWaveformType::NK_WaveformType_Noise_White` | valeur d'énumération |
| `audio::WaveformType::PULSE` | `audio::NkWaveformType::NK_WaveformType_Pulse` | valeur d'énumération |
| `audio::WaveformType::SAWTOOTH` | `audio::NkWaveformType::NK_WaveformType_Sawtooth` | valeur d'énumération |
| `audio::WaveformType::SINE` | `audio::NkWaveformType::NK_WaveformType_Sine` | valeur d'énumération |
| `audio::WaveformType::SQUARE` | `audio::NkWaveformType::NK_WaveformType_Square` | valeur d'énumération |
| `audio::WaveformType::TRIANGLE` | `audio::NkWaveformType::NK_WaveformType_Triangle` | valeur d'énumération |
| `audio::AudioEngine::ReprendreSortie` | `audio::NkAudioEngine::ResumeOutput` | méthode |
| `audio::AudioEngine::SortieSuspendue` | `audio::NkAudioEngine::IsOutputSuspended` | méthode |
| `audio::AudioEngine::SuspendreSortie` | `audio::NkAudioEngine::SuspendOutput` | méthode |
| `audio::AudioSample::mAllocator` | `audio::NkAudioSample::Allocator` | champ |
