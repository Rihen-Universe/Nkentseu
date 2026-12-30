---
titre: Migrating NKAudio: former and new names
resume: The former names of NKAudio and their English names, taken from the renaming tables.
ordre: 91
versions: dev
cles: migration renaming former names new names english enumerations headers nkaudio
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

The whole guide and the method: [Moving to the English names](@/guides/migration-noms-anglais).

## The names

| Former name | New name | Kind |
|---|---|---|
| `audio::AiffStream` | `audio::NkAiffStream` | class |
| `audio::AlsaAudioBackend` | `audio::NkAlsaAudioBackend` | class |
| `audio::AudioAnalyzer` | `audio::NkAudioAnalyzer` | class |
| `audio::AudioBackendFactory` | `audio::NkAudioBackendFactory` | class |
| `audio::AudioEngine` | `audio::NkAudioEngine` | class |
| `audio::AudioGenerator` | `audio::NkAudioGenerator` | class |
| `audio::AudioLoader` | `audio::NkAudioLoader` | class |
| `audio::AudioMixer` | `audio::NkAudioMixer` | class |
| `audio::AudioStreamPlayer` | `audio::NkAudioStreamPlayer` | class |
| `audio::BiquadFilter` | `audio::NkBiquadFilter` | class |
| `audio::ChorusEffect` | `audio::NkChorusEffect` | class |
| `audio::CompressorEffect` | `audio::NkCompressorEffect` | class |
| `audio::ContainerAudioStream` | `audio::NkContainerAudioStream` | class |
| `audio::CoreAudioBackend` | `audio::NkCoreAudioBackend` | class |
| `audio::DelayEffect` | `audio::NkDelayEffect` | class |
| `audio::DirectSoundAudioBackend` | `audio::NkDirectSoundAudioBackend` | class |
| `audio::DistortionEffect` | `audio::NkDistortionEffect` | class |
| `audio::Eq3BandEffect` | `audio::NkEq3BandEffect` | class |
| `audio::IAudioBackend` | `audio::NkIAudioBackend` | class |
| `audio::IAudioEffect` | `audio::NkIAudioEffect` | class |
| `audio::IAudioStream` | `audio::NkIAudioStream` | class |
| `audio::LimiterEffect` | `audio::NkLimiterEffect` | class |
| `audio::MemoryStream` | `audio::NkMemoryStream` | class |
| `audio::NullAudioBackend` | `audio::NkNullAudioBackend` | class |
| `audio::OHAudioBackend` | `audio::NkOHAudioBackend` | class |
| `audio::OpenSLESAudioBackend` | `audio::NkOpenSLESAudioBackend` | class |
| `audio::ReverbEffect` | `audio::NkReverbEffect` | class |
| `audio::WasapiAudioBackend` | `audio::NkWasapiAudioBackend` | class |
| `audio::WavStream` | `audio::NkWavStream` | class |
| `audio::WebAudioBackend` | `audio::NkWebAudioBackend` | class |
| `audio::AdsrEnvelope` | `audio::NkAdsrEnvelope` | struct |
| `audio::AudioEngineConfig` | `audio::NkAudioEngineConfig` | struct |
| `audio::AudioHandle` | `audio::NkAudioHandle` | struct |
| `audio::AudioListener3D` | `audio::NkAudioListener3D` | struct |
| `audio::AudioSample` | `audio::NkAudioSample` | struct |
| `audio::AudioSource3D` | `audio::NkAudioSource3D` | struct |
| `audio::BackendEntry` | `audio::NkBackendEntry` | struct |
| `audio::FftResult` | `audio::NkFftResult` | struct |
| `audio::FLACBitReader` | `audio::NkFLACBitReader` | struct |
| `audio::SpatialResult` | `audio::NkSpatialResult` | struct |
| `audio::StreamInfo` | `audio::NkStreamInfo` | struct |
| `audio::Voice` | `audio::NkEngineVoice` | struct |
| `audio::VoiceParams` | `audio::NkVoiceParams` | struct |
| `audio::AttenuationModel` | `audio::NkAttenuationModel` | enum |
| `audio::AudioBackendType` | `audio::NkAudioBackendType` | enum |
| `audio::AudioEffectType` | `audio::NkAudioEffectType` | enum |
| `audio::AudioFormat` | `audio::NkAudioFormat` | enum |
| `audio::FLACMetaBlockType` | `audio::NkFLACMetaBlockType` | enum |
| `audio::ResamplingQuality` | `audio::NkResamplingQuality` | enum |
| `audio::SampleFormat` | `audio::NkSampleFormat` | enum |
| `audio::VoiceState` | `audio::NkVoiceState` | enum |
| `audio::WaveformType` | `audio::NkWaveformType` | enum |
| `audio::AttenuationModel::EXPONENTIAL` | `audio::NkAttenuationModel::NK_AttenuationModel_Exponential` | enum value |
| `audio::AttenuationModel::INVERSE` | `audio::NkAttenuationModel::NK_AttenuationModel_Inverse` | enum value |
| `audio::AttenuationModel::LINEAR` | `audio::NkAttenuationModel::NK_AttenuationModel_Linear` | enum value |
| `audio::AttenuationModel::NONE` | `audio::NkAttenuationModel::NK_AttenuationModel_None` | enum value |
| `audio::AudioBackendType::AAUDIO` | `audio::NkAudioBackendType::NK_AudioBackendType_Aaudio` | enum value |
| `audio::AudioBackendType::ALSA` | `audio::NkAudioBackendType::NK_AudioBackendType_Alsa` | enum value |
| `audio::AudioBackendType::AUTO` | `audio::NkAudioBackendType::NK_AudioBackendType_Auto` | enum value |
| `audio::AudioBackendType::CORE_AUDIO` | `audio::NkAudioBackendType::NK_AudioBackendType_Core_Audio` | enum value |
| `audio::AudioBackendType::CUSTOM` | `audio::NkAudioBackendType::NK_AudioBackendType_Custom` | enum value |
| `audio::AudioBackendType::DIRECTSOUND` | `audio::NkAudioBackendType::NK_AudioBackendType_Direct_Sound` | enum value |
| `audio::AudioBackendType::NULL_OUTPUT` | `audio::NkAudioBackendType::NK_AudioBackendType_Null_Output` | enum value |
| `audio::AudioBackendType::OPEN_SL_ES` | `audio::NkAudioBackendType::NK_AudioBackendType_Open_Sl_ES` | enum value |
| `audio::AudioBackendType::PULSE_AUDIO` | `audio::NkAudioBackendType::NK_AudioBackendType_Pulse_Audio` | enum value |
| `audio::AudioBackendType::WASAPI` | `audio::NkAudioBackendType::NK_AudioBackendType_Wasapi` | enum value |
| `audio::AudioBackendType::WEB_AUDIO` | `audio::NkAudioBackendType::NK_AudioBackendType_Web_Audio` | enum value |
| `audio::AudioEffectType::AUTOPAN` | `audio::NkAudioEffectType::NK_AudioEffectType_Autopan` | enum value |
| `audio::AudioEffectType::BAND_PASS` | `audio::NkAudioEffectType::NK_AudioEffectType_Band_Pass` | enum value |
| `audio::AudioEffectType::CHORUS` | `audio::NkAudioEffectType::NK_AudioEffectType_Chorus` | enum value |
| `audio::AudioEffectType::COMPRESSOR` | `audio::NkAudioEffectType::NK_AudioEffectType_Compressor` | enum value |
| `audio::AudioEffectType::DELAY` | `audio::NkAudioEffectType::NK_AudioEffectType_Delay` | enum value |
| `audio::AudioEffectType::DISTORTION` | `audio::NkAudioEffectType::NK_AudioEffectType_Distortion` | enum value |
| `audio::AudioEffectType::ECHO` | `audio::NkAudioEffectType::NK_AudioEffectType_Echo` | enum value |
| `audio::AudioEffectType::EQ_3BAND` | `audio::NkAudioEffectType::NK_AudioEffectType_Eq_3_Band` | enum value |
| `audio::AudioEffectType::EQ_PARAMETRIC` | `audio::NkAudioEffectType::NK_AudioEffectType_Eq_Parametric` | enum value |
| `audio::AudioEffectType::FLANGER` | `audio::NkAudioEffectType::NK_AudioEffectType_Flanger` | enum value |
| `audio::AudioEffectType::GATE` | `audio::NkAudioEffectType::NK_AudioEffectType_Gate` | enum value |
| `audio::AudioEffectType::HIGH_PASS` | `audio::NkAudioEffectType::NK_AudioEffectType_High_Pass` | enum value |
| `audio::AudioEffectType::LIMITER` | `audio::NkAudioEffectType::NK_AudioEffectType_Limiter` | enum value |
| `audio::AudioEffectType::LOW_PASS` | `audio::NkAudioEffectType::NK_AudioEffectType_Low_Pass` | enum value |
| `audio::AudioEffectType::NONE` | `audio::NkAudioEffectType::NK_AudioEffectType_None` | enum value |
| `audio::AudioEffectType::NOTCH` | `audio::NkAudioEffectType::NK_AudioEffectType_Notch` | enum value |
| `audio::AudioEffectType::PHASER` | `audio::NkAudioEffectType::NK_AudioEffectType_Phaser` | enum value |
| `audio::AudioEffectType::PITCH_SHIFT` | `audio::NkAudioEffectType::NK_AudioEffectType_Pitch_Shift` | enum value |
| `audio::AudioEffectType::REVERB` | `audio::NkAudioEffectType::NK_AudioEffectType_Reverb` | enum value |
| `audio::AudioEffectType::TIME_STRETCH` | `audio::NkAudioEffectType::NK_AudioEffectType_Time_Stretch` | enum value |
| `audio::AudioEffectType::TREMOLO` | `audio::NkAudioEffectType::NK_AudioEffectType_Tremolo` | enum value |
| `audio::AudioEffectType::VIBRATO` | `audio::NkAudioEffectType::NK_AudioEffectType_Vibrato` | enum value |
| `audio::AudioFormat::AIFF` | `audio::NkAudioFormat::NK_AudioFormat_Aiff` | enum value |
| `audio::AudioFormat::FLAC` | `audio::NkAudioFormat::NK_AudioFormat_FLAC` | enum value |
| `audio::AudioFormat::MP3` | `audio::NkAudioFormat::NK_AudioFormat_MP3` | enum value |
| `audio::AudioFormat::OGG` | `audio::NkAudioFormat::NK_AudioFormat_OGG` | enum value |
| `audio::AudioFormat::OPUS` | `audio::NkAudioFormat::NK_AudioFormat_Opus` | enum value |
| `audio::AudioFormat::RAW` | `audio::NkAudioFormat::NK_AudioFormat_Raw` | enum value |
| `audio::AudioFormat::UNKNOWN` | `audio::NkAudioFormat::NK_AudioFormat_Unknown` | enum value |
| `audio::AudioFormat::WAV` | `audio::NkAudioFormat::NK_AudioFormat_WAV` | enum value |
| `audio::BiquadFilter::FilterType::ALL_PASS` | `audio::NkBiquadFilter::FilterType::NK_FilterType_All_Pass` | enum value |
| `audio::BiquadFilter::FilterType::BAND_PASS` | `audio::NkBiquadFilter::FilterType::NK_FilterType_Band_Pass` | enum value |
| `audio::BiquadFilter::FilterType::HIGH_PASS` | `audio::NkBiquadFilter::FilterType::NK_FilterType_High_Pass` | enum value |
| `audio::BiquadFilter::FilterType::HIGH_SHELF` | `audio::NkBiquadFilter::FilterType::NK_FilterType_High_Shelf` | enum value |
| `audio::BiquadFilter::FilterType::LOW_PASS` | `audio::NkBiquadFilter::FilterType::NK_FilterType_Low_Pass` | enum value |
| `audio::BiquadFilter::FilterType::LOW_SHELF` | `audio::NkBiquadFilter::FilterType::NK_FilterType_Low_Shelf` | enum value |
| `audio::BiquadFilter::FilterType::NOTCH` | `audio::NkBiquadFilter::FilterType::NK_FilterType_Notch` | enum value |
| `audio::BiquadFilter::FilterType::PEAK_EQ` | `audio::NkBiquadFilter::FilterType::NK_FilterType_Peak_Eq` | enum value |
| `audio::ContainerAudioStream::Codec::AAC` | `audio::NkContainerAudioStream::Codec::NK_Codec_Aac` | enum value |
| `audio::ContainerAudioStream::Codec::OPUS` | `audio::NkContainerAudioStream::Codec::NK_Codec_Opus` | enum value |
| `audio::ContainerAudioStream::Codec::PCM` | `audio::NkContainerAudioStream::Codec::NK_Codec_PCM` | enum value |
| `audio::DistortionEffect::DistortionType::FUZZ` | `audio::NkDistortionEffect::DistortionType::NK_DistortionType_Fuzz` | enum value |
| `audio::DistortionEffect::DistortionType::HARD` | `audio::NkDistortionEffect::DistortionType::NK_DistortionType_Hard` | enum value |
| `audio::DistortionEffect::DistortionType::OVERDRIVE` | `audio::NkDistortionEffect::DistortionType::NK_DistortionType_Overdrive` | enum value |
| `audio::DistortionEffect::DistortionType::SOFT` | `audio::NkDistortionEffect::DistortionType::NK_DistortionType_Soft` | enum value |
| `audio::ResamplingQuality::LINEAR` | `audio::NkResamplingQuality::NK_ResamplingQuality_Linear` | enum value |
| `audio::ResamplingQuality::SINC_4` | `audio::NkResamplingQuality::NK_ResamplingQuality_Sinc_4` | enum value |
| `audio::ResamplingQuality::SINC_8` | `audio::NkResamplingQuality::NK_ResamplingQuality_Sinc_8` | enum value |
| `audio::SampleFormat::FLOAT_32` | `audio::NkSampleFormat::NK_SampleFormat_Float_32` | enum value |
| `audio::SampleFormat::FLOAT_64` | `audio::NkSampleFormat::NK_SampleFormat_Float_64` | enum value |
| `audio::SampleFormat::INT_16` | `audio::NkSampleFormat::NK_SampleFormat_Int_16` | enum value |
| `audio::SampleFormat::INT_24` | `audio::NkSampleFormat::NK_SampleFormat_Int_24` | enum value |
| `audio::SampleFormat::INT_32` | `audio::NkSampleFormat::NK_SampleFormat_Int_32` | enum value |
| `audio::SampleFormat::INT_8` | `audio::NkSampleFormat::NK_SampleFormat_Int_8` | enum value |
| `audio::SampleFormat::UNKNOWN` | `audio::NkSampleFormat::NK_SampleFormat_Unknown` | enum value |
| `audio::VoiceState::FINISHED` | `audio::NkVoiceState::NK_VoiceState_Finished` | enum value |
| `audio::VoiceState::FREE` | `audio::NkVoiceState::NK_VoiceState_Free` | enum value |
| `audio::VoiceState::PAUSED` | `audio::NkVoiceState::NK_VoiceState_Paused` | enum value |
| `audio::VoiceState::PLAYING` | `audio::NkVoiceState::NK_VoiceState_Playing` | enum value |
| `audio::VoiceState::STOPPING` | `audio::NkVoiceState::NK_VoiceState_Stopping` | enum value |
| `audio::WaveformType::NOISE_PINK` | `audio::NkWaveformType::NK_WaveformType_Noise_Pink` | enum value |
| `audio::WaveformType::NOISE_WHITE` | `audio::NkWaveformType::NK_WaveformType_Noise_White` | enum value |
| `audio::WaveformType::PULSE` | `audio::NkWaveformType::NK_WaveformType_Pulse` | enum value |
| `audio::WaveformType::SAWTOOTH` | `audio::NkWaveformType::NK_WaveformType_Sawtooth` | enum value |
| `audio::WaveformType::SINE` | `audio::NkWaveformType::NK_WaveformType_Sine` | enum value |
| `audio::WaveformType::SQUARE` | `audio::NkWaveformType::NK_WaveformType_Square` | enum value |
| `audio::WaveformType::TRIANGLE` | `audio::NkWaveformType::NK_WaveformType_Triangle` | enum value |
| `audio::AudioEngine::ReprendreSortie` | `audio::NkAudioEngine::ResumeOutput` | method |
| `audio::AudioEngine::SortieSuspendue` | `audio::NkAudioEngine::IsOutputSuspended` | method |
| `audio::AudioEngine::SuspendreSortie` | `audio::NkAudioEngine::SuspendOutput` | method |
| `audio::AudioSample::mAllocator` | `audio::NkAudioSample::Allocator` | field |
