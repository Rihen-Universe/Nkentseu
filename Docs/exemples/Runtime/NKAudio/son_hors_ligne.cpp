// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKAudio) : du son sans fichier et sans haut-parleur. Un la à 440 Hz synthétisé, ses
// mesures (crête, RMS, FFT), un accord normalisé puis fondu, une mise bout à bout, et la reconnaissance d'un
// format par ses premiers octets. Rien ne passe par la carte son : tout se calcule en mémoire, sans moteur ni fil
// audio. Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à
// son_hors_ligne.attendu. Les valeurs s'écrivent en millièmes (des entiers : la même sortie partout).
#include "NKAudio/NkAudio.h"
#include "NKContainers/String/NkPrint.h"

namespace {
	nkentseu::int32 Milliemes(nkentseu::float32 v) {
		return (nkentseu::int32)(v * 1000.f + (v < 0.f ? -0.5f : 0.5f));
	}

	const char *NomDuFormat(nkentseu::audio::AudioFormat format) {
		using nkentseu::audio::AudioFormat;
		switch (format) {
			case AudioFormat::WAV:
				return "WAV";
			case AudioFormat::MP3:
				return "MP3";
			case AudioFormat::OGG:
				return "OGG";
			case AudioFormat::FLAC:
				return "FLAC";
			case AudioFormat::OPUS:
				return "OPUS";
			case AudioFormat::AIFF:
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
	// AudioLoader::Free la rend à la fin.
	AudioSample la = AudioGenerator::GenerateTone(440.0f, 1.0f, WaveformType::SINE, 48000, 0.5f);
	NkPrintln("ton : {} trames, {} canal, {} Hz, duree {} ms", (int32)la.frameCount, la.channels, la.sampleRate,
			  Milliemes(la.GetDuration()));
	// [/extrait]

	// [extrait:mesures]
	// La crête vaut l'amplitude, le RMS d'une sinusoïde l'amplitude divisée par racine de 2.
	NkPrintln("crete {} ; RMS {} (milliemes)", Milliemes(AudioAnalyzer::CalculatePeak(la)),
			  Milliemes(AudioAnalyzer::CalculateRms(la)));
	// (DetectPitch n'est pas montré ici : il rend 475 Hz pour ce la, défaut noté dans NkAudio.h.)
	// La FFT range l'énergie par case de fréquence ; la case la plus forte encadre 440 Hz.
	FftResult fft = AudioAnalyzer::ComputeFft(la, 4096);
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
	AudioSample accord = AudioGenerator::GenerateChord(frequences, 3, 1.0f, nullptr, 48000);
	AudioMixer mixeur(48000, 1);
	NkPrintln("accord : crete {} a la creation", Milliemes(AudioAnalyzer::CalculatePeak(accord)));
	mixeur.Normalize(accord, 0.95f);
	NkPrintln("accord : crete {} apres Normalize", Milliemes(AudioAnalyzer::CalculatePeak(accord)));
	mixeur.FadeOut(accord, 0.5f);
	NkPrintln("accord : derniere trame {} apres FadeOut", Milliemes(accord.data[accord.frameCount - 1]));
	// [/extrait]

	// [extrait:bout_a_bout]
	// La mise bout à bout rend un sample NEUF au taux et aux canaux du mixeur ; les sources restent intactes.
	AudioSample morceaux[2] = {la, accord};
	AudioSample suite = mixeur.Concatenate(morceaux, 2);
	NkPrintln("bout a bout : {} trames ({} ms)", (int32)suite.frameCount, Milliemes(suite.GetDuration()));
	// [/extrait]

	// [extrait:format]
	// Le format se reconnaît par les premiers octets du fichier, pas par son nom.
	const uint8 wav[12] = {'R', 'I', 'F', 'F', 0, 0, 0, 0, 'W', 'A', 'V', 'E'};
	const uint8 flac[4] = {'f', 'L', 'a', 'C'};
	const uint8 texte[4] = {'t', 'e', 'x', 't'};
	NkPrintln("octets RIFF..WAVE : {} ; fLaC : {} ; text : {}", NomDuFormat(AudioLoader::DetectFormat(wav, 12)),
			  NomDuFormat(AudioLoader::DetectFormat(flac, 4)), NomDuFormat(AudioLoader::DetectFormat(texte, 4)));
	NkPrintln("chemin musique.OGG : {}", NomDuFormat(AudioLoader::DetectFormatFromPath("musique.OGG")));
	// [/extrait]

	AudioLoader::Free(suite);
	AudioLoader::Free(accord);
	AudioLoader::Free(la);
	return 0;
}
