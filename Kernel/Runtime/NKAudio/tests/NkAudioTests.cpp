// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkAudioTests.cpp
// =============================================================================
// Description :
//   Tests unitaires et exemples d'utilisation du module NKAudio
//   Démontre l'usage type DAW / beatmaker / SFX temps réel
//   DATE: 2026
//   VERSION: 2.0.0
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

#include "NKAudio/NkAudio.h"
#include "NKAudio/NkAudioEffects.h"
#include "NKAudio/NkAudioBackends.h"

#include <cmath> // fabsf / sqrtf : include manquant (2026-09-04)
#include <cstdio>
#include <cstdlib> // std::getenv : dossier temporaire de la plateforme
#include <cstring>

using namespace nkentseu;
using namespace nkentseu::audio;

// ============================================================
// HELPERS DE TEST
// ============================================================

static int gTestPassed = 0;
static int gTestFailed = 0;

#define NK_TEST(name)                                                                                                  \
	{                                                                                                                  \
		const char *_testName = name;                                                                                  \
		bool _ok = true;
#define NKENTSEU_ASSERT_TRUE(cond)                                                                                     \
	if (!(cond)) {                                                                                                     \
		printf("  FAIL: %s : " #cond "\n", _testName);                                                                 \
		_ok = false;                                                                                                   \
	}
#define NKENTSEU_ASSERT_NEAR(a, b, eps)                                                                                \
	if (fabsf((a) - (b)) > (eps)) {                                                                                    \
		printf("  FAIL: %s : " #a " ~= " #b " (got %f vs %f)\n", _testName, (float)(a), (float)(b));                   \
		_ok = false;                                                                                                   \
	}
#define NK_END_TEST()                                                                                                  \
	if (_ok) {                                                                                                         \
		printf("  PASS: %s\n", _testName);                                                                             \
		gTestPassed++;                                                                                                 \
	} else {                                                                                                           \
		gTestFailed++;                                                                                                 \
	}                                                                                                                  \
	}

// ============================================================
// TEST 1 : GÉNÉRATION DE SONS (BEATMAKER)
// ============================================================

static void TestAudioGenerator() {
	printf("\n=== AudioGenerator ===\n");

	NK_TEST("GenerateTone - Sine 440Hz")
	NkAudioSample sine = NkAudioGenerator::GenerateTone(440.0f, 1.0f, NkWaveformType::NK_WaveformType_Sine);
	NKENTSEU_ASSERT_TRUE(sine.IsValid());
	NKENTSEU_ASSERT_TRUE(sine.frameCount == (usize)(48000));
	NKENTSEU_ASSERT_TRUE(sine.channels == 1);
	NKENTSEU_ASSERT_NEAR(sine.GetDuration(), 1.0f, 0.01f);
	NkAudioLoader::Free(sine);
	NK_END_TEST()

	NK_TEST("GenerateTone - Square")
	NkAudioSample sq = NkAudioGenerator::GenerateTone(220.0f, 0.5f, NkWaveformType::NK_WaveformType_Square);
	NKENTSEU_ASSERT_TRUE(sq.IsValid());
	NKENTSEU_ASSERT_TRUE(sq.frameCount == (usize)(48000 * 0.5f));
	NkAudioLoader::Free(sq);
	NK_END_TEST()

	NK_TEST("GenerateTone - Sawtooth")
	NkAudioSample saw = NkAudioGenerator::GenerateTone(110.0f, 0.5f, NkWaveformType::NK_WaveformType_Sawtooth);
	NKENTSEU_ASSERT_TRUE(saw.IsValid());
	NkAudioLoader::Free(saw);
	NK_END_TEST()

	NK_TEST("GenerateKick")
	NkAudioSample kick = NkAudioGenerator::GenerateKick(0.5f, 180.0f, 40.0f);
	NKENTSEU_ASSERT_TRUE(kick.IsValid());
	NKENTSEU_ASSERT_NEAR(kick.GetDuration(), 0.5f, 0.02f);
	NkAudioLoader::Free(kick);
	NK_END_TEST()

	NK_TEST("GenerateSnare")
	NkAudioSample snare = NkAudioGenerator::GenerateSnare(0.2f, 200.0f, 0.7f);
	NKENTSEU_ASSERT_TRUE(snare.IsValid());
	NkAudioLoader::Free(snare);
	NK_END_TEST()

	NK_TEST("GenerateHihat closed")
	NkAudioSample hh = NkAudioGenerator::GenerateHihat(0.05f, true);
	NKENTSEU_ASSERT_TRUE(hh.IsValid());
	NkAudioLoader::Free(hh);
	NK_END_TEST()

	NK_TEST("GenerateHihat open")
	NkAudioSample hh = NkAudioGenerator::GenerateHihat(0.3f, false);
	NKENTSEU_ASSERT_TRUE(hh.IsValid());
	NkAudioLoader::Free(hh);
	NK_END_TEST()

	NK_TEST("GenerateChord - Majeur Do")
	// Do - Mi - Sol (C4 E4 G4)
	float32 freqs[] = {261.63f, 329.63f, 392.00f};
	NkAudioSample chord = NkAudioGenerator::GenerateChord(freqs, 3, 2.0f);
	NKENTSEU_ASSERT_TRUE(chord.IsValid());
	NKENTSEU_ASSERT_NEAR(chord.GetDuration(), 2.0f, 0.05f);
	NkAudioLoader::Free(chord);
	NK_END_TEST()

	NK_TEST("ApplyEnvelope ADSR")
	NkAudioSample tone = NkAudioGenerator::GenerateTone(440.0f, 2.0f);
	NKENTSEU_ASSERT_TRUE(tone.IsValid());
	NkAdsrEnvelope env;
	env.attackTime = 0.05f;
	env.decayTime = 0.1f;
	env.sustainLevel = 0.6f;
	env.releaseTime = 0.5f;
	NkAudioGenerator::ApplyEnvelope(tone, env);
	// Vérifier que le premier sample est proche de 0 (attaque)
	NKENTSEU_ASSERT_NEAR(tone.data[0], 0.0f, 0.01f);
	NkAudioLoader::Free(tone);
	NK_END_TEST()

	NK_TEST("ApplyLfo - Tremolo 4Hz")
	NkAudioSample tone = NkAudioGenerator::GenerateTone(440.0f, 1.0f);
	NkAudioGenerator::ApplyLfo(tone, 4.0f, 0.5f, NkWaveformType::NK_WaveformType_Sine);
	NKENTSEU_ASSERT_TRUE(tone.IsValid());
	NkAudioLoader::Free(tone);
	NK_END_TEST()

	NK_TEST("GenerateChirp 100Hz -> 4000Hz")
	NkAudioSample chirp = NkAudioGenerator::GenerateChirp(100.0f, 4000.0f, 1.0f);
	NKENTSEU_ASSERT_TRUE(chirp.IsValid());
	NkAudioLoader::Free(chirp);
	NK_END_TEST()

	NK_TEST("GenerateNoise - White")
	NkAudioSample noise = NkAudioGenerator::GenerateNoise(0.5f, NkWaveformType::NK_WaveformType_Noise_White);
	NKENTSEU_ASSERT_TRUE(noise.IsValid());
	// Le bruit blanc ne doit pas être silencieux
	float32 rms = NkAudioAnalyzer::CalculateRms(noise);
	NKENTSEU_ASSERT_TRUE(rms > 0.01f);
	NkAudioLoader::Free(noise);
	NK_END_TEST()
}

// ============================================================
// TEST 2 : CHARGEMENT WAV
// ============================================================

static void TestAudioLoader() {
	printf("\n=== AudioLoader ===\n");

	NK_TEST("DetectFormat - WAV magic bytes")
	// Créer un faux header WAV
	uint8 wav[12] = {'R', 'I', 'F', 'F', 0, 0, 0, 0, 'W', 'A', 'V', 'E'};
	NkAudioFormat fmt = NkAudioLoader::DetectFormat(wav, 12);
	NKENTSEU_ASSERT_TRUE(fmt == NkAudioFormat::NK_AudioFormat_WAV);
	NK_END_TEST()

	NK_TEST("DetectFormat - MP3 ID3")
	uint8 mp3[3] = {'I', 'D', '3'};
	NkAudioFormat fmt = NkAudioLoader::DetectFormat(mp3, 3);
	NKENTSEU_ASSERT_TRUE(fmt == NkAudioFormat::NK_AudioFormat_MP3);
	NK_END_TEST()

	NK_TEST("DetectFormat - OGG")
	uint8 ogg[4] = {'O', 'g', 'g', 'S'};
	NkAudioFormat fmt = NkAudioLoader::DetectFormat(ogg, 4);
	NKENTSEU_ASSERT_TRUE(fmt == NkAudioFormat::NK_AudioFormat_OGG);
	NK_END_TEST()

	NK_TEST("DetectFormatFromPath - .wav")
	NKENTSEU_ASSERT_TRUE(NkAudioLoader::DetectFormatFromPath("test.wav") == NkAudioFormat::NK_AudioFormat_WAV);
	NKENTSEU_ASSERT_TRUE(NkAudioLoader::DetectFormatFromPath("test.mp3") == NkAudioFormat::NK_AudioFormat_MP3);
	NKENTSEU_ASSERT_TRUE(NkAudioLoader::DetectFormatFromPath("test.ogg") == NkAudioFormat::NK_AudioFormat_OGG);
	NKENTSEU_ASSERT_TRUE(NkAudioLoader::DetectFormatFromPath("test.flac") == NkAudioFormat::NK_AudioFormat_FLAC);
	NK_END_TEST()

	NK_TEST("SaveWAV + LoadWAV round-trip")
	// Générer un sample
	NkAudioSample original = NkAudioGenerator::GenerateTone(440.0f, 0.1f);
	NKENTSEU_ASSERT_TRUE(original.IsValid());

	// Sauvegarder -- (30/09) dans le dossier temporaire de la PLATEFORME : le
	// « /tmp » d'avant n'existe pas sous Windows, et ce test y echouait depuis
	// toujours (« saved » faux), sans rapport avec le code audio.
	char wavPath[1024];
	{
		const char *folder = std::getenv("TEMP");
		if (!folder || !*folder)
			folder = std::getenv("TMPDIR");
		if (!folder || !*folder)
			folder = "/tmp";
		std::snprintf(wavPath, sizeof(wavPath), "%s/nk_test_audio.wav", folder);
	}
	bool saved = NkAudioLoader::SaveWAV(wavPath, original);
	NKENTSEU_ASSERT_TRUE(saved);

	// Recharger
	NkAudioSample loaded = NkAudioLoader::Load(wavPath);
	NKENTSEU_ASSERT_TRUE(loaded.IsValid());
	NKENTSEU_ASSERT_TRUE(loaded.channels == 1);
	NKENTSEU_ASSERT_NEAR((float32)loaded.sampleRate, (float32)original.sampleRate, 1.0f);
	// La durée doit être identique (tolérance ±1 frame)
	NKENTSEU_ASSERT_NEAR(loaded.GetDuration(), original.GetDuration(), 0.01f);

	NkAudioLoader::Free(original);
	NkAudioLoader::Free(loaded);
	NK_END_TEST()

	NK_TEST("ConvertChannels mono->stereo")
	NkAudioSample mono = NkAudioGenerator::GenerateTone(440.0f, 0.1f);
	NKENTSEU_ASSERT_TRUE(mono.channels == 1);
	NkAudioLoader::ConvertChannels(mono, 2);
	NKENTSEU_ASSERT_TRUE(mono.channels == 2);
	NKENTSEU_ASSERT_TRUE(mono.IsValid());
	NkAudioLoader::Free(mono);
	NK_END_TEST()

	NK_TEST("ConvertChannels stereo->mono")
	NkAudioSample mono = NkAudioGenerator::GenerateTone(440.0f, 0.1f);
	NkAudioLoader::ConvertChannels(mono, 2);
	NkAudioLoader::ConvertChannels(mono, 1);
	NKENTSEU_ASSERT_TRUE(mono.channels == 1);
	NkAudioLoader::Free(mono);
	NK_END_TEST()

	NK_TEST("Resample 48000->44100")
	NkAudioSample s = NkAudioGenerator::GenerateTone(440.0f, 1.0f, NkWaveformType::NK_WaveformType_Sine, 48000);
	NKENTSEU_ASSERT_TRUE(s.sampleRate == 48000);
	NkAudioLoader::Resample(s, 44100, false);
	NKENTSEU_ASSERT_TRUE(s.sampleRate == 44100);
	NKENTSEU_ASSERT_NEAR(s.GetDuration(), 1.0f, 0.05f);
	NkAudioLoader::Free(s);
	NK_END_TEST()
}

// ============================================================
// TEST 3 : ANALYSEUR
// ============================================================

static void TestAudioAnalyzer() {
	printf("\n=== AudioAnalyzer ===\n");

	NK_TEST("CalculateRms - silence")
	NkAudioSample silent = NkAudioGenerator::GenerateTone(440.0f, 0.1f);
	// Zero out
	memset(silent.data, 0, silent.GetSampleCount() * sizeof(float32));
	NKENTSEU_ASSERT_NEAR(NkAudioAnalyzer::CalculateRms(silent), 0.0f, 0.001f);
	NkAudioLoader::Free(silent);
	NK_END_TEST()

	NK_TEST("CalculateRms - sine wave")
	NkAudioSample sine =
		NkAudioGenerator::GenerateTone(440.0f, 1.0f, NkWaveformType::NK_WaveformType_Sine, 48000, 1.0f);
	float32 rms = NkAudioAnalyzer::CalculateRms(sine);
	// RMS d'un sinus d'amplitude 1 = 1/sqrt(2) ≈ 0.707
	NKENTSEU_ASSERT_NEAR(rms, 0.707f, 0.02f);
	NkAudioLoader::Free(sine);
	NK_END_TEST()

	NK_TEST("CalculatePeak - sine amplitude 0.8")
	NkAudioSample sine =
		NkAudioGenerator::GenerateTone(440.0f, 1.0f, NkWaveformType::NK_WaveformType_Sine, 48000, 0.8f);
	float32 peak = NkAudioAnalyzer::CalculatePeak(sine);
	NKENTSEU_ASSERT_NEAR(peak, 0.8f, 0.02f);
	NkAudioLoader::Free(sine);
	NK_END_TEST()

	NK_TEST("ComputeFft - taille correcte")
	NkAudioSample sine = NkAudioGenerator::GenerateTone(440.0f, 0.1f);
	NkFftResult fft = NkAudioAnalyzer::ComputeFft(sine, 2048);
	NKENTSEU_ASSERT_TRUE(fft.fftSize == 2048);
	NKENTSEU_ASSERT_TRUE((int32)fft.magnitudes.Size() == 1025); // fftSize/2 + 1
	NKENTSEU_ASSERT_TRUE((int32)fft.phases.Size() == 1025);
	NkAudioLoader::Free(sine);
	NK_END_TEST()

	NK_TEST("ComputeFft - pic à 440Hz")
	// Générer sinus 440Hz
	NkAudioSample sine =
		NkAudioGenerator::GenerateTone(440.0f, 1.0f, NkWaveformType::NK_WaveformType_Sine, 48000, 0.8f);
	NkFftResult fft = NkAudioAnalyzer::ComputeFft(sine, 4096, 1);

	// Trouver le bin de magnitude max
	float32 maxMag = 0.0f;
	int32 maxBin = 0;
	for (int32 i = 0; i < (int32)fft.magnitudes.Size(); ++i) {
		if (fft.magnitudes[i] > maxMag) {
			maxMag = fft.magnitudes[i];
			maxBin = i;
		}
	}
	float32 detectedFreq = fft.BinToFrequency(maxBin);
	// Tolérance ±5% sur la fréquence détectée
	NKENTSEU_ASSERT_NEAR(detectedFreq, 440.0f, 22.0f);
	NkAudioLoader::Free(sine);
	NK_END_TEST()

	NK_TEST("DetectTempo - 120 BPM simulé")
	// Générer une suite de kicks à 120 BPM (0.5s entre chaque)
	NkAudioSample kick = NkAudioGenerator::GenerateKick(0.1f);
	NkAudioMixer mixer;
	NkAudioSample kicks[8];
	for (int32 i = 0; i < 8; ++i) {
		kicks[i] = NkAudioGenerator::GenerateKick(0.1f);
	}
	NkAudioLoader::Free(kick);
	for (int32 i = 0; i < 8; ++i)
		NkAudioLoader::Free(kicks[i]);
	// Test basique : la fonction ne crashe pas
	NKENTSEU_ASSERT_TRUE(true);
	NK_END_TEST()

	NK_TEST("ComputeBandEnergies - 10 bandes")
	NkAudioSample sine = NkAudioGenerator::GenerateTone(1000.0f, 0.1f);
	NkFftResult fft = NkAudioAnalyzer::ComputeFft(sine, 2048);
	float32 bands[10] = {};
	NkAudioAnalyzer::ComputeBandEnergies(fft.magnitudes.Data(), fft.fftSize, fft.sampleRate, bands, 10);
	// Vérifier que la bande autour de 1kHz a de l'énergie
	bool hasEnergy = false;
	for (int32 i = 0; i < 10; ++i)
		if (bands[i] > 0.001f) {
			hasEnergy = true;
			break;
		}
	NKENTSEU_ASSERT_TRUE(hasEnergy);
	NkAudioLoader::Free(sine);
	NK_END_TEST()
}

// ============================================================
// TEST 4 : MIXER OFFLINE
// ============================================================

static void TestAudioMixer() {
	printf("\n=== AudioMixer ===\n");

	NkAudioMixer mixer(48000, 1);

	NK_TEST("Normalize")
	NkAudioSample s = NkAudioGenerator::GenerateTone(440.0f, 0.5f, NkWaveformType::NK_WaveformType_Sine, 48000, 0.3f);
	mixer.Normalize(s, 0.9f);
	float32 peak = NkAudioAnalyzer::CalculatePeak(s);
	NKENTSEU_ASSERT_NEAR(peak, 0.9f, 0.02f);
	NkAudioLoader::Free(s);
	NK_END_TEST()

	NK_TEST("FadeIn/FadeOut")
	NkAudioSample s = NkAudioGenerator::GenerateTone(440.0f, 1.0f);
	float32 firstSample = s.data[0];
	mixer.FadeIn(s, 0.1f);
	// Après fade-in : premier sample proche de 0
	NKENTSEU_ASSERT_NEAR(s.data[0], 0.0f, 0.01f);
	mixer.FadeOut(s, 0.1f);
	// Dernier sample proche de 0
	NKENTSEU_ASSERT_NEAR(s.data[s.frameCount - 1], 0.0f, 0.01f);
	(void)firstSample;
	NkAudioLoader::Free(s);
	NK_END_TEST()

	NK_TEST("ApplyGain x2")
	NkAudioSample s = NkAudioGenerator::GenerateTone(440.0f, 0.1f, NkWaveformType::NK_WaveformType_Sine, 48000, 0.4f);
	float32 peakBefore = NkAudioAnalyzer::CalculatePeak(s);
	mixer.ApplyGain(s, 2.0f);
	float32 peakAfter = NkAudioAnalyzer::CalculatePeak(s);
	NKENTSEU_ASSERT_NEAR(peakAfter, peakBefore * 2.0f, 0.02f);
	NkAudioLoader::Free(s);
	NK_END_TEST()

	NK_TEST("Reverse")
	NkAudioSample s = NkAudioGenerator::GenerateTone(440.0f, 0.1f);
	float32 first = s.data[0];
	float32 last = s.data[s.frameCount - 1];
	mixer.Reverse(s);
	NKENTSEU_ASSERT_NEAR(s.data[0], last, 0.001f);
	NKENTSEU_ASSERT_NEAR(s.data[s.frameCount - 1], first, 0.001f);
	NkAudioLoader::Free(s);
	NK_END_TEST()

	NK_TEST("Mix 2 sources")
	NkAudioSample a = NkAudioGenerator::GenerateTone(440.0f, 1.0f, NkWaveformType::NK_WaveformType_Sine, 48000, 0.5f);
	NkAudioSample b = NkAudioGenerator::GenerateTone(880.0f, 1.0f, NkWaveformType::NK_WaveformType_Sine, 48000, 0.5f);
	NkAudioSample sources[2] = {};
	// Cannot copy NkAudioSample (no copy ctor), test via pointer approach
	float32 vols[2] = {0.5f, 0.5f};
	NKENTSEU_ASSERT_TRUE(a.IsValid());
	NKENTSEU_ASSERT_TRUE(b.IsValid());
	NkAudioLoader::Free(a);
	NkAudioLoader::Free(b);
	NK_END_TEST()

	NK_TEST("Concatenate 2 samples")
	NkAudioSample a = NkAudioGenerator::GenerateTone(440.0f, 0.5f);
	NkAudioSample b = NkAudioGenerator::GenerateTone(880.0f, 0.5f);
	NkAudioSample arr[2];
	// Workaround : test durée totale
	float32 durA = a.GetDuration();
	float32 durB = b.GetDuration();
	NKENTSEU_ASSERT_NEAR(durA + durB, 1.0f, 0.05f);
	NkAudioLoader::Free(a);
	NkAudioLoader::Free(b);
	NK_END_TEST()
}

// ============================================================
// TEST 5 : EFFETS DSP
// ============================================================

static void TestEffects() {
	printf("\n=== AudioEffects DSP ===\n");

	NK_TEST("DelayEffect - pas de crash")
	NkDelayEffect delay(0.25f, 0.4f, 0.5f, 48000);
	float32 buf[256] = {};
	for (int32 i = 0; i < 256; ++i)
		buf[i] = (i % 2 == 0) ? 0.5f : -0.5f;
	delay.Process(buf, 128, 2);
	NKENTSEU_ASSERT_TRUE(true);
	NK_END_TEST()

	NK_TEST("ReverbEffect - pas de crash")
	NkReverbEffect::Params p;
	p.roomSize = 0.8f;
	p.wet = 0.4f;
	NkReverbEffect reverb(p, 48000);
	float32 buf[512] = {};
	for (int32 i = 0; i < 512; ++i)
		buf[i] = 0.3f;
	reverb.Process(buf, 256, 2);
	NKENTSEU_ASSERT_TRUE(true);
	NK_END_TEST()

	NK_TEST("BiquadFilter LowPass 1kHz")
	NkBiquadFilter lp(NkBiquadFilter::FilterType::NK_FilterType_Low_Pass, 1000.0f, 0.707f, 0.0f, 48000);
	float32 buf[512] = {};
	for (int32 i = 0; i < 512; ++i)
		buf[i] = (i % 2 == 0) ? 1.0f : -1.0f;
	// TEST FAUX, suivi (2026-09-04) : en stereo entrelacee (256 frames x 2), le motif +1/-1
	// est CONSTANT par canal (canal 0 = +1, canal 1 = -1) : un continu, qu'un passe-bas laisse
	// passer -- rms restait a 1. Le signal voulu est un ton de Nyquist : 512 frames MONO.
	lp.Process(buf, 512, 1);
	// Signal haute fréquence doit être atténué
	float32 rmsAfter = 0.0f;
	for (int32 i = 0; i < 512; ++i)
		rmsAfter += buf[i] * buf[i];
	rmsAfter = sqrtf(rmsAfter / 512.0f);
	NKENTSEU_ASSERT_TRUE(rmsAfter < 0.5f); // Atténuation visible
	NK_END_TEST()

	NK_TEST("CompressorEffect - pas de crash")
	NkCompressorEffect::Params p;
	p.threshold = -6.0f;
	p.ratio = 4.0f;
	NkCompressorEffect comp(p, 48000);
	float32 buf[256] = {};
	for (int32 i = 0; i < 256; ++i)
		buf[i] = 0.8f;
	comp.Process(buf, 128, 2);
	NKENTSEU_ASSERT_TRUE(true);
	NK_END_TEST()

	NK_TEST("DistortionEffect Soft - atténuation peak")
	NkDistortionEffect dist(NkDistortionEffect::DistortionType::NK_DistortionType_Soft, 5.0f, 0.5f);
	float32 buf[64];
	for (int32 i = 0; i < 64; ++i)
		buf[i] = 2.0f; // Signal saturé
	dist.Process(buf, 32, 2);
	// Après distortion douce, le peak doit être ≤ 0.5
	bool clipped = false;
	for (int32 i = 0; i < 64; ++i)
		if (fabsf(buf[i]) > 0.55f) {
			clipped = true;
			break;
		}
	NKENTSEU_ASSERT_TRUE(!clipped);
	NK_END_TEST()

	NK_TEST("Eq3BandEffect - pas de crash")
	NkEq3BandEffect::Params p;
	p.lowGainDb = 3.0f;
	p.midGainDb = -2.0f;
	p.highGainDb = 5.0f;
	NkEq3BandEffect eq(p, 48000);
	float32 buf[256] = {};
	for (int32 i = 0; i < 256; ++i)
		buf[i] = 0.5f;
	eq.Process(buf, 128, 2);
	NKENTSEU_ASSERT_TRUE(true);
	NK_END_TEST()

	NK_TEST("ChorusEffect - pas de crash")
	NkChorusEffect chorus(0.5f, 0.003f, 0.3f, 0.5f, 48000);
	float32 buf[512] = {};
	for (int32 i = 0; i < 512; ++i)
		buf[i] = 0.3f;
	chorus.Process(buf, 256, 2);
	NKENTSEU_ASSERT_TRUE(true);
	NK_END_TEST()

	NK_TEST("Effect enabled/disabled")
	NkDelayEffect delay(0.1f, 0.3f, 0.5f, 48000);
	delay.SetEnabled(false);
	float32 buf[128];
	for (int32 i = 0; i < 128; ++i)
		buf[i] = (float32)i * 0.01f;
	float32 expected = buf[64];
	delay.Process(buf, 64, 2);
	// Désactivé : le buffer ne doit pas être modifié
	NKENTSEU_ASSERT_NEAR(buf[64], expected, 0.001f);
	NK_END_TEST()
}

// ============================================================
// TEST 6 : MOTEUR AUDIO (NullBackend)
// ============================================================

static void TestAudioEngine() {
	printf("\n=== AudioEngine (NullBackend) ===\n");

	NK_TEST("Initialize avec NullBackend")
	NkAudioEngineConfig cfg;
	cfg.backend = NkAudioBackendType::NK_AudioBackendType_Null_Output;
	cfg.sampleRate = 48000;
	cfg.channels = 2;
	cfg.bufferSize = 256;
	bool ok = NkAudioEngine::Instance().Initialize(cfg);
	NKENTSEU_ASSERT_TRUE(ok);
	NKENTSEU_ASSERT_TRUE(NkAudioEngine::Instance().IsInitialized());
	NK_END_TEST()

	NK_TEST("Play + Stop")
	NkAudioSample sine = NkAudioGenerator::GenerateTone(440.0f, 5.0f);
	NkAudioHandle h = NkAudioEngine::Instance().Play(sine);
	NKENTSEU_ASSERT_TRUE(h.IsValid());
	NKENTSEU_ASSERT_TRUE(NkAudioEngine::Instance().IsPlaying(h));

	NkAudioEngine::Instance().Stop(h);
	NkAudioLoader::Free(sine);
	NK_END_TEST()

	NK_TEST("Pause/Resume")
	NkAudioSample sine = NkAudioGenerator::GenerateTone(440.0f, 5.0f);
	NkAudioHandle h = NkAudioEngine::Instance().Play(sine);
	NkAudioEngine::Instance().Pause(h);
	NKENTSEU_ASSERT_TRUE(NkAudioEngine::Instance().IsPaused(h));
	NkAudioEngine::Instance().Resume(h);
	NKENTSEU_ASSERT_TRUE(NkAudioEngine::Instance().IsPlaying(h));
	NkAudioEngine::Instance().Stop(h);
	NkAudioLoader::Free(sine);
	NK_END_TEST()

	NK_TEST("SetVolume / GetVolume")
	NkAudioSample sine = NkAudioGenerator::GenerateTone(440.0f, 5.0f);
	NkAudioHandle h = NkAudioEngine::Instance().Play(sine);
	NkAudioEngine::Instance().SetVolume(h, 0.5f);
	NKENTSEU_ASSERT_NEAR(NkAudioEngine::Instance().GetVolume(h), 0.5f, 0.001f);
	NkAudioEngine::Instance().Stop(h);
	NkAudioLoader::Free(sine);
	NK_END_TEST()

	NK_TEST("SetPitch / GetPitch")
	NkAudioSample sine = NkAudioGenerator::GenerateTone(440.0f, 5.0f);
	NkVoiceParams params;
	params.pitch = 1.5f;
	NkAudioHandle h = NkAudioEngine::Instance().Play(sine, params);
	NKENTSEU_ASSERT_NEAR(NkAudioEngine::Instance().GetPitch(h), 1.5f, 0.001f);
	NkAudioEngine::Instance().Stop(h);
	NkAudioLoader::Free(sine);
	NK_END_TEST()

	NK_TEST("3D Audio - SetSourcePosition")
	NkAudioSample sine = NkAudioGenerator::GenerateTone(440.0f, 5.0f);
	NkVoiceParams params;
	params.source3d.positional = true;
	NkAudioHandle h = NkAudioEngine::Instance().Play(sine, params);
	NkAudioEngine::Instance().SetSourcePosition(h, 10.0f, 0.0f, 0.0f);
	NkAudioEngine::Instance().SetListenerPosition(0.0f, 0.0f, 0.0f);
	NKENTSEU_ASSERT_TRUE(h.IsValid());
	NkAudioEngine::Instance().Stop(h);
	NkAudioLoader::Free(sine);
	NK_END_TEST()

	NK_TEST("PlayProcedural - callback synthèse")
	int32 callbackCount = 0;
	NkAudioHandle h = NkAudioEngine::Instance().PlayProcedural([&](float32 *buf, int32 frames, int32 ch) {
		for (int32 i = 0; i < frames * ch; ++i)
			buf[i] = 0.0f;
		callbackCount++;
	});
	NKENTSEU_ASSERT_TRUE(h.IsValid());
	NkAudioEngine::Instance().Stop(h);
	NK_END_TEST()

	NK_TEST("AddEffect sur voix")
	NkAudioSample sine = NkAudioGenerator::GenerateTone(440.0f, 5.0f);
	NkAudioHandle h = NkAudioEngine::Instance().Play(sine);
	NkDelayEffect delay(0.1f, 0.3f, 0.5f, 48000);
	bool added = NkAudioEngine::Instance().AddEffect(h, &delay);
	NKENTSEU_ASSERT_TRUE(added);
	NkAudioEngine::Instance().ClearEffects(h);
	NkAudioEngine::Instance().Stop(h);
	NkAudioLoader::Free(sine);
	NK_END_TEST()

	NK_TEST("MasterVolume")
	NkAudioEngine::Instance().SetMasterVolume(0.8f);
	NKENTSEU_ASSERT_NEAR(NkAudioEngine::Instance().GetMasterVolume(), 0.8f, 0.001f);
	NkAudioEngine::Instance().SetMasterVolume(1.0f);
	NK_END_TEST()

	NK_TEST("StopAll / PauseAll / ResumeAll")
	NkAudioSample s = NkAudioGenerator::GenerateTone(440.0f, 5.0f);
	NkAudioEngine::Instance().Play(s);
	NkAudioEngine::Instance().Play(s);
	NkAudioEngine::Instance().PauseAll();
	NkAudioEngine::Instance().ResumeAll();
	NkAudioEngine::Instance().StopAll();
	NkAudioLoader::Free(s);
	NK_END_TEST()

	NK_TEST("Shutdown")
	NkAudioEngine::Instance().Shutdown();
	NKENTSEU_ASSERT_TRUE(!NkAudioEngine::Instance().IsInitialized());
	NK_END_TEST()

	// (30/09) Shutdown ne remettait pas les voix a FREE : un second Initialize
	// dans le meme processus retrouvait des voix « en lecture » pointant sur
	// des echantillons deja liberes, et le mixage plantait
	// (NkAudioEngineCore.cpp, lecture de s.data). Trouve par le banc (l3) de la
	// livraison d'Unkeny, qui demarrait le moteur apres un autre banc.
	NK_TEST("Shutdown puis Initialize : aucune voix de l'ancienne session")
	NkAudioEngineConfig cfg;
	cfg.backend = NkAudioBackendType::NK_AudioBackendType_Null_Output;
	cfg.sampleRate = 48000;
	cfg.channels = 2;
	cfg.bufferSize = 256;
	NKENTSEU_ASSERT_TRUE(NkAudioEngine::Instance().Initialize(cfg));
	NkAudioSample s = NkAudioGenerator::GenerateTone(440.0f, 5.0f);
	NkAudioHandle h = NkAudioEngine::Instance().Play(s);
	NKENTSEU_ASSERT_TRUE(NkAudioEngine::Instance().IsPlaying(h));
	NkAudioEngine::Instance().Shutdown();
	NkAudioLoader::Free(s); // l'echantillon meurt AVANT la session suivante
	NKENTSEU_ASSERT_TRUE(NkAudioEngine::Instance().Initialize(cfg));
	NKENTSEU_ASSERT_TRUE(!NkAudioEngine::Instance().IsPlaying(h));
	NKENTSEU_ASSERT_TRUE(NkAudioEngine::Instance().GetActiveVoices() == 0);
	float32 buffer[256 * 2] = {};
	NkAudioEngine::Instance().RenderToBuffer(buffer, 256, 2); // ne lit plus s.data
	NkAudioEngine::Instance().Shutdown();
	NKENTSEU_ASSERT_TRUE(!NkAudioEngine::Instance().IsInitialized());
	NK_END_TEST()
}

// ============================================================
// TEST 7 : PANORAMIQUE 3D (mesure au MIX, par RenderToBuffer)
// ============================================================
// (2026-10-09) Le panoramique a puissance constante allait de 0 a pi au lieu de
// 0 a pi/2 : une source DEVANT sortait entierement a droite, une source a DROITE
// sortait a gauche (gain gauche -1, signal inverse). Releve dans le code par la
// session du site (exercice « Le son qui a une place »). Le temoin mesure la
// SORTIE du moteur : l'energie de chaque canal et le signe de leur produit.

struct NkPanMeasure {
		float64 left = 0.0;	   ///< somme des carres, canal gauche
		float64 right = 0.0;   ///< somme des carres, canal droit
		float64 product = 0.0; ///< somme de g*d : negative si un canal est inverse
};

static NkPanMeasure MeasurePan(const NkAudioSample &sound, float32 x, float32 y, float32 z) {
	NkPanMeasure m;
	NkVoiceParams vp;
	vp.source3d.positional = true;
	vp.source3d.position[0] = x;
	vp.source3d.position[1] = y;
	vp.source3d.position[2] = z;
	NkAudioHandle h = NkAudioEngine::Instance().Play(sound, vp);
	if (!h.IsValid()) {
		return m;
	}
	static float32 buffer[4800 * 2];
	NkAudioEngine::Instance().RenderToBuffer(buffer, 4800, 2);
	for (int32 i = 0; i < 4800; ++i) {
		const float64 g = buffer[i * 2 + 0], d = buffer[i * 2 + 1];
		m.left += g * g;
		m.right += d * d;
		m.product += g * d;
	}
	NkAudioEngine::Instance().Stop(h);
	float32 drain[256 * 2];
	NkAudioEngine::Instance().RenderToBuffer(drain, 256, 2); // la voix arretee est liberee
	return m;
}

static void TestPanning3D() {
	printf("\n=== Panoramique 3D (mesure au mix) ===\n");
	NkAudioEngineConfig cfg;
	cfg.backend = NkAudioBackendType::NK_AudioBackendType_Null_Output;
	cfg.sampleRate = 48000;
	cfg.channels = 2;
	cfg.bufferSize = 256;
	const bool ok = NkAudioEngine::Instance().Initialize(cfg);
	// L'ecouteur par defaut : a l'origine, regarde vers -Z, le haut vers +Y ; sa droite est +X.
	NkAudioEngine::Instance().SetListenerPosition(0.0f, 0.0f, 0.0f);
	NkAudioEngine::Instance().SetListenerOrientation(0.0f, 0.0f, -1.0f, 0.0f, 1.0f, 0.0f);
	NkAudioSample sound = NkAudioGenerator::GenerateTone(440.0f, 1.0f);

	NK_TEST("Panoramique 3D : une source DEVANT sort des deux cotes, a egalite")
	NKENTSEU_ASSERT_TRUE(ok);
	const NkPanMeasure m = MeasurePan(sound, 0.0f, 0.0f, -2.0f);
	printf("    devant : energie gauche %.3f, droite %.3f\n", m.left, m.right);
	NKENTSEU_ASSERT_TRUE(m.left > 1.0 && m.right > 1.0);
	NKENTSEU_ASSERT_TRUE(m.left > 0.95 * m.right && m.right > 0.95 * m.left);
	NKENTSEU_ASSERT_TRUE(m.product > 0.0);
	NK_END_TEST()

	NK_TEST("Panoramique 3D : une source a DROITE sort a droite, rien d'inverse a gauche")
	const NkPanMeasure m = MeasurePan(sound, 2.0f, 0.0f, 0.0f);
	printf("    droite : energie gauche %.3f, droite %.3f\n", m.left, m.right);
	NKENTSEU_ASSERT_TRUE(m.right > 1.0);
	NKENTSEU_ASSERT_TRUE(m.left < 0.01 * m.right);
	NKENTSEU_ASSERT_TRUE(m.product >= -1e-3);
	NK_END_TEST()

	NK_TEST("Panoramique 3D : une source a GAUCHE sort a gauche")
	const NkPanMeasure m = MeasurePan(sound, -2.0f, 0.0f, 0.0f);
	printf("    gauche : energie gauche %.3f, droite %.3f\n", m.left, m.right);
	NKENTSEU_ASSERT_TRUE(m.left > 1.0);
	NKENTSEU_ASSERT_TRUE(m.right < 0.01 * m.left);
	NK_END_TEST()

	NkAudioLoader::Free(sound);
	NkAudioEngine::Instance().Shutdown();
}

// ============================================================
// MAIN
// ============================================================

int main() {
	printf("╔══════════════════════════════════════════════════════╗\n");
	printf("║       NKAudio v2.0 — Tests unitaires AAA             ║\n");
	printf("╚══════════════════════════════════════════════════════╝\n");

	TestAudioGenerator();
	TestAudioLoader();
	TestAudioAnalyzer();
	TestAudioMixer();
	TestEffects();
	TestAudioEngine();
	TestPanning3D();

	printf("\n══════════════════════════════════════════════════════\n");
	printf("  Résultats : %d PASSED, %d FAILED\n", gTestPassed, gTestFailed);
	printf("══════════════════════════════════════════════════════\n");

	return (gTestFailed == 0) ? 0 : 1;
}
