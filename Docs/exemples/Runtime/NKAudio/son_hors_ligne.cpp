/**
 * @file son_hors_ligne.cpp
 * @brief Exemple de la documentation (NKAudio) : du son sans fichier et sans haut-parleur. Un la à 440 Hz synthétisé, ses
 *        mesures (crête, RMS, FFT), un accord normalisé puis fondu, une mise bout à bout, et la reconnaissance d'un
 *        format par ses premiers octets. Rien ne passe par la carte son : tout se calcule en mémoire, sans moteur ni fil
 *        audio. Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à
 *        son_hors_ligne.attendu. Les valeurs s'écrivent en millièmes (des entiers : la même sortie partout).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKAudio/NkAudio.h"
#include "NKContainers/String/NkPrint.h"

namespace {
	nkentseu::int32 Milliemes(nkentseu::float32 v) {
		return (nkentseu::int32)(v * 1000.f + (v < 0.f ? -0.5f : 0.5f));
	}

	const char *NomDuFormat(nkentseu::audio::NkAudioFormat format) {
		using nkentseu::audio::NkAudioFormat;
		switch (format) {
			case NkAudioFormat::NK_AudioFormat_WAV:
				return "WAV";
			case NkAudioFormat::NK_AudioFormat_MP3:
				return "MP3";
			case NkAudioFormat::NK_AudioFormat_OGG:
				return "OGG";
			case NkAudioFormat::NK_AudioFormat_FLAC:
				return "FLAC";
			case NkAudioFormat::NK_AudioFormat_Opus:
				return "OPUS";
			case NkAudioFormat::NK_AudioFormat_Aiff:
				return "AIFF";
			default:
				return "inconnu";
		}
	}
} // namespace

int main() {
	using namespace nkentseu;
	using namespace nkentseu::audio;

	// [extrait:ton]
	// Un la (440 Hz) d'une seconde, mono, à 48 000 Hz, d'amplitude 0,5. Le sample possède sa mémoire :
	// NkAudioLoader::Free la rend à la fin.
	NkAudioSample la = NkAudioGenerator::GenerateTone(440.0f, 1.0f, NkWaveformType::NK_WaveformType_Sine, 48000, 0.5f);
	NkPrintln("ton : {} trames, {} canal, {} Hz, duree {} ms", (int32)la.frameCount, la.channels, la.sampleRate,
			  Milliemes(la.GetDuration()));
	// [/extrait]

	// [extrait:mesures]
	// La crête vaut l'amplitude, le RMS d'une sinusoïde l'amplitude divisée par racine de 2.
	NkPrintln("crete {} ; RMS {} (milliemes)", Milliemes(NkAudioAnalyzer::CalculatePeak(la)),
			  Milliemes(NkAudioAnalyzer::CalculateRms(la)));
	// (DetectPitch n'est pas montré ici : il rend 475 Hz pour ce la, défaut noté dans NkAudio.h.)
	// La FFT range l'énergie par case de fréquence ; la case la plus forte encadre 440 Hz.
	NkFftResult fft = NkAudioAnalyzer::ComputeFft(la, 4096);
	int32 meilleure = 0;
	for (int32 b = 1; b < (int32)fft.magnitudes.Size(); ++b) {
		if (fft.magnitudes[b] > fft.magnitudes[meilleure])
			meilleure = b;
	}
	NkPrintln("FFT 4096 : case la plus forte {} ({} Hz)", meilleure, (int32)(fft.BinToFrequency(meilleure) + 0.5f));
	// [/extrait]

	// [extrait:accord]
	// Un accord de do majeur (synthèse additive), ramené par le mixeur à une crête de 0,95, puis fondu en sortie
	// sur sa dernière demi-seconde : la dernière trame est presque muette.
	const float32 frequences[3] = {261.63f, 329.63f, 392.00f};
	NkAudioSample accord = NkAudioGenerator::GenerateChord(frequences, 3, 1.0f, nullptr, 48000);
	NkAudioMixer mixeur(48000, 1);
	NkPrintln("accord : crete {} a la creation", Milliemes(NkAudioAnalyzer::CalculatePeak(accord)));
	mixeur.Normalize(accord, 0.95f);
	NkPrintln("accord : crete {} apres Normalize", Milliemes(NkAudioAnalyzer::CalculatePeak(accord)));
	mixeur.FadeOut(accord, 0.5f);
	NkPrintln("accord : derniere trame {} apres FadeOut", Milliemes(accord.data[accord.frameCount - 1]));
	// [/extrait]

	// [extrait:bout_a_bout]
	// La mise bout à bout rend un sample NEUF au taux et aux canaux du mixeur ; les sources restent intactes.
	NkAudioSample morceaux[2] = {la, accord};
	NkAudioSample suite = mixeur.Concatenate(morceaux, 2);
	NkPrintln("bout a bout : {} trames ({} ms)", (int32)suite.frameCount, Milliemes(suite.GetDuration()));
	// [/extrait]

	// [extrait:format]
	// Le format se reconnaît par les premiers octets du fichier, pas par son nom.
	const uint8 wav[12] = {'R', 'I', 'F', 'F', 0, 0, 0, 0, 'W', 'A', 'V', 'E'};
	const uint8 flac[4] = {'f', 'L', 'a', 'C'};
	const uint8 texte[4] = {'t', 'e', 'x', 't'};
	NkPrintln("octets RIFF..WAVE : {} ; fLaC : {} ; text : {}", NomDuFormat(NkAudioLoader::DetectFormat(wav, 12)),
			  NomDuFormat(NkAudioLoader::DetectFormat(flac, 4)), NomDuFormat(NkAudioLoader::DetectFormat(texte, 4)));
	NkPrintln("chemin musique.OGG : {}", NomDuFormat(NkAudioLoader::DetectFormatFromPath("musique.OGG")));
	// [/extrait]

	NkAudioLoader::Free(suite);
	NkAudioLoader::Free(accord);
	NkAudioLoader::Free(la);
	return 0;
}
