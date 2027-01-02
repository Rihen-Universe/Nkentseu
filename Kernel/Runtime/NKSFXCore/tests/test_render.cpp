/**
 * @file test_render.cpp
 * @brief Le banc du rendu : même son au bit près, plafond, bords, couture des boucles, paramètres, échantillons (R1 à
 * R7).
 * @details À lancer depuis la racine du dépôt (R7 lit les recettes de presets/). Chaque critère porte sa contre-épreuve
 * : R1 AU BIT : même graine, même fichier WAV à l'octet ; autre graine, autre son. CONTRE-ÉPREUVES :
 *               sfx-hasard-sans-graine (deux rendus diffèrent) et sfx-graine-ignoree (deux graines se valent) ;
 *            R2 PLAFOND : une recette poussée à +40 dB reste sous -1 dB, sans un seul palier d'écrêtage ;
 * CONTRE-ÉPREUVE : sfx-sans-plafond ; R3 BORDS : un son qui commence et finit en pleine force part de zéro et y
 * revient, sans marche ; CONTRE-ÉPREUVE : sfx-bords-bruts ; R4 COUTURE : une boucle ne casse pas plus à sa couture
 * qu'ailleurs, et un tour de préchauffe de plus ne la change pas ; CONTRE-ÉPREUVE : sfx-boucle-sans-prechauffe ; R5
 * PARAMÈTRES : la hauteur suit le paramètre, ses bornes tiennent, un nom inconnu est refusé ; R6 ÉCHANTILLON : un
 * enregistrement se relit à sa hauteur ; absent, l'échec dit son nom ; R7 LES RECETTES LIVRÉES : les vingt, chacune sur
 * trois graines : R1, plafond tenu sans y toucher, bords et couture, membrane centrée.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include <Unitest/TestMacro.h>
#include <Unitest/Unitest.h>

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/Text/NkOutput.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkFile.h"
#include "NKSFXCore/NkSfxFormat.h"
#include "NKSFXCore/NkSfxMeasure.h"
#include "NKSFXCore/NkSfxRender.h"

using namespace nkentseu;

namespace {

	const char kFolder[] = "Build/Tests/NKSFXCore"; ///< les fichiers du banc, hors des sources

	const char *const kPresets[] = {"moteur",	 "frein",		 "derapage",	   "nid_de_poule",	"choc_de_tole",
									"turbo",	 "pluie",		 "vent",		   "tonnerre",		"goutte_flaque",
									"pas_terre", "pas_bitume",	 "bouton_survole", "bouton_presse", "validation",
									"erreur",	 "notification", "pion_pose",	   "piece_gagnee",	"victoire"};

	/// Une recette courte avec un peu de tout.
	const char kMixed[] = "nksfx 1\n"
						  "recette nom=melange duree=0.4 canaux=2 gain=-9\n"
						  "variation hauteur=1 volume=1\n"
						  "couche nom=ton type=ton duree=0.4 volume=-9\n"
						  "ton forme=scie frequence=220\n"
						  "filtre type=passe-bas frequence=900\n"
						  "courbe cible=filtre cles=0:2,1:-1\n"
						  "ondulation cible=hauteur forme=hasard frequence=8 profondeur=0.5\n"
						  "fin\n"
						  "couche nom=grains type=grains duree=0.4 volume=-9 largeur=0.8\n"
						  "grains debit=120 souffle=0.5 ecart=12\n"
						  "fin\n"
						  "couche nom=modes type=modes duree=0.4 volume=-9\n"
						  "modes frequence=500 nombre=12\n"
						  "fin\n"
						  "reverberation salle=0.5 niveau=0.3\n";

	/// Une boucle où un défaut de couture s'entendrait : un ton pur et un bruit grave, des effets à mémoire longue.
	const char kLoop[] = "nksfx 1\n"
						 "recette nom=boucle duree=1.5 boucle=oui canaux=2\n"
						 "couche nom=ton type=ton volume=-12\n"
						 "ton forme=sinus frequence=97.3\n"
						 "ondulation cible=hauteur forme=sinus frequence=0.9 profondeur=1\n"
						 "fin\n"
						 "couche nom=souffle type=bruit volume=-9 largeur=1\n"
						 "bruit couleur=brun\n"
						 "filtre type=passe-bas frequence=120 q=4\n"
						 "filtre type=passe-bas frequence=200\n"
						 "ondulation cible=filtre forme=hasard frequence=1.1 profondeur=1\n"
						 "fin\n"
						 "couche nom=grains type=grains volume=-15\n"
						 "grains debit=6 frequenceMin=80 frequenceMax=160 chuteMin=0.1 chuteMax=0.2 attaque=0.02\n"
						 "fin\n"
						 "echo temps=0.3 retour=0.5 melange=0.3\n"
						 "reverberation salle=0.8 niveau=0.3\n";

	/// Un son sans aucun contour : il commence et finit en pleine force.
	const char kBlunt[] = "nksfx 1\n"
						  "recette nom=brut duree=0.2\n"
						  "couche nom=ton type=ton duree=0.2 volume=-6\n"
						  "ton frequence=212.5 phase=0.25\n"
						  "enveloppe attaque=0 chute=0 soutien=1 relache=0\n"
						  "fin\n";

	sfx::NkSfxRecipe gRecipe; ///< hors de la pile : une recette pèse une vingtaine de kilo-octets

	/// Lit une recette du banc.
	bool Read(const char *text) {
		uint32 size = 0u;
		while (text[size] != '\0') {
			++size;
		}
		sfx::NkSfxFormatError error;
		const bool read = sfx::NkSfxReadText(text, size, gRecipe, &error);
		if (!read) {
			NkPrintfOutput("recette du banc refusée, ligne %u : %s\n", error.line, error.reason);
		}
		return read;
	}

	/// Un rendu qui se libère tout seul.
	struct NkRendered {
			audio::NkAudioSample sample;
			sfx::NkSfxRenderReport report;
			sfx::NkSfxMeasure measure;
			bool done = false;

			NkRendered(const sfx::NkSfxRecipe &recipe, const sfx::NkSfxRenderSettings &settings) {
				done = sfx::NkSfxRender(recipe, settings, sample, &report);
				measure = sfx::NkSfxMeasureSample(sample);
			}

			explicit NkRendered(uint32 seed) {
				sfx::NkSfxRenderSettings settings;
				settings.seed = seed;
				done = sfx::NkSfxRender(gRecipe, settings, sample, &report);
				measure = sfx::NkSfxMeasureSample(sample);
			}

			NkRendered(const NkRendered &) = delete;
			NkRendered &operator=(const NkRendered &) = delete;

			~NkRendered() {
				audio::NkAudioLoader::Free(sample);
			}
	};

	/// Vrai si deux fichiers ont les mêmes octets, et au moins un.
	bool SameFiles(const char *a, const char *b) {
		const NkVector<nk_uint8> first = NkFile::ReadAllBytes(a);
		const NkVector<nk_uint8> second = NkFile::ReadAllBytes(b);
		if (first.Size() == 0u || first.Size() != second.Size()) {
			return false;
		}
		for (usize i = 0u; i < first.Size(); ++i) {
			if (first[i] != second[i]) {
				return false;
			}
		}
		return true;
	}

	/// La plus longue suite d'échantillons égaux collés à la crête d'un canal : 1 pour une onde entière, plus pour un
	/// écrêtage.
	uint32 LongestFlatTop(const audio::NkAudioSample &sample) {
		float32 peak = 0.f;
		for (usize i = 0u; i < sample.GetSampleCount(); ++i) {
			const float32 value = sample.data[i] < 0.f ? -sample.data[i] : sample.data[i];
			peak = value > peak ? value : peak;
		}
		uint32 longest = 0u;
		uint32 run = 0u;
		for (usize i = 0u; i < sample.frameCount; ++i) {
			const float32 value = sample.data[i * static_cast<usize>(sample.channels)];
			run = (value < 0.f ? -value : value) >= peak * 0.99999f ? run + 1u : 0u;
			longest = run > longest ? run : longest;
		}
		return longest;
	}

	/// Le plus grand écart entre deux sons de même taille ; 1000 si les tailles diffèrent.
	float32 LargestGap(const audio::NkAudioSample &a, const audio::NkAudioSample &b) {
		if (a.GetSampleCount() != b.GetSampleCount()) {
			return 1000.f;
		}
		float32 largest = 0.f;
		for (usize i = 0u; i < a.GetSampleCount(); ++i) {
			const float32 gap = a.data[i] > b.data[i] ? a.data[i] - b.data[i] : b.data[i] - a.data[i];
			largest = gap > largest ? gap : largest;
		}
		return largest;
	}

	/// Un paramètre réglé à une valeur fixe.
	sfx::NkSfxParameterValue Set(const char *name, float32 value) {
		sfx::NkSfxParameterValue result;
		for (uint32 i = 0u; name[i] != '\0' && i + 1u < sfx::NK_SFX_NAME_MAX; ++i) {
			result.name[i] = name[i];
		}
		result.value = value;
		result.endValue = value;
		return result;
	}

} // namespace

TEST_CASE(NKSFXCoreRender, R1_SameBits) {
	ASSERT_TRUE_MSG(Read(kMixed), "la recette du banc se lit");
	ASSERT_TRUE_MSG(NkDirectory::Exists(kFolder) || NkDirectory::CreateRecursive(kFolder), "le dossier du banc existe");
	const NkRendered first(5u);
	const NkRendered second(5u);
	const NkRendered other(6u);
	ASSERT_TRUE_MSG(first.done && second.done && other.done, "les trois rendus aboutissent");
	char a[256];
	char b[256];
	char c[256];
	NkSnprintf(a, sizeof(a), "%s/r1_a.wav", kFolder);
	NkSnprintf(b, sizeof(b), "%s/r1_b.wav", kFolder);
	NkSnprintf(c, sizeof(c), "%s/r1_c.wav", kFolder);
	const bool saved = audio::NkAudioLoader::SaveWAV(a, first.sample) &&
					   audio::NkAudioLoader::SaveWAV(b, second.sample) &&
					   audio::NkAudioLoader::SaveWAV(c, other.sample);
	ASSERT_TRUE_MSG(saved, "les trois fichiers s'écrivent");
	ASSERT_TRUE_MSG(first.measure.fingerprint == second.measure.fingerprint, "même graine : mêmes bits en mémoire");
	ASSERT_TRUE_MSG(SameFiles(a, b), "même graine : mêmes octets dans le fichier");
	ASSERT_TRUE_MSG(!SameFiles(a, c) && LargestGap(first.sample, other.sample) > 0.01f, "autre graine : autre son");
}

TEST_CASE(NKSFXCoreRender, R2_Ceiling) {
	ASSERT_TRUE_MSG(Read(kMixed), "la recette du banc se lit");
	const NkRendered calm(1u);
	gRecipe.gain = 40.f;
	const NkRendered loud(1u);
	NkPrintfOutput("[R2] calme %.2f dB (retiré %.2f) ; poussé %.2f dB (retiré %.2f) ; palier %u\n",
				   static_cast<float64>(calm.measure.peakDb), static_cast<float64>(calm.report.reductionDb),
				   static_cast<float64>(loud.measure.peakDb), static_cast<float64>(loud.report.reductionDb),
				   LongestFlatTop(loud.sample));
	ASSERT_TRUE_MSG(loud.done && loud.measure.peakDb < -1.f, "à +40 dB, la crête reste sous -1 dB");
	ASSERT_TRUE_MSG(loud.report.reductionDb > 20.f, "et le rapport dit ce qui a été retiré");
	ASSERT_TRUE_MSG(LongestFlatTop(loud.sample) == 1u, "aucun palier d'écrêtage");
	ASSERT_TRUE_MSG(calm.report.reductionDb == 0.f, "NÉGATIF : un son sage n'est pas touché");
	for (usize i = 0u; i < loud.sample.GetSampleCount(); ++i) {
		const float32 x = loud.sample.data[i] * 4.f;
		loud.sample.data[i] = x > 0.8f ? 0.8f : (x < -0.8f ? -0.8f : x);
	}
	ASSERT_TRUE_MSG(LongestFlatTop(loud.sample) > 3u, "NÉGATIF : un vrai écrêtage se voit");
}

TEST_CASE(NKSFXCoreRender, R3_Edges) {
	ASSERT_TRUE_MSG(Read(kBlunt), "la recette du banc se lit");
	const NkRendered blunt(1u);
	float32 step = 0.f;
	for (uint32 i = 1u; i < 8u; ++i) {
		const float32 gap = blunt.sample.data[i] - blunt.sample.data[i - 1u];
		step = gap > step ? gap : (-gap > step ? -gap : step);
	}
	NkPrintfOutput("[R3] premier %.5f, dernier %.5f, plus forte marche au départ %.5f\n",
				   static_cast<float64>(blunt.measure.firstSample), static_cast<float64>(blunt.measure.lastSample),
				   static_cast<float64>(step));
	ASSERT_TRUE_MSG(blunt.done && blunt.measure.peakDb > -7.f, "NÉGATIF : le son est bien fort au milieu");
	ASSERT_TRUE_MSG(blunt.measure.firstSample < 0.001f && blunt.measure.lastSample < 0.001f,
					"les bords partent de zéro");
	ASSERT_TRUE_MSG(step < 0.1f, "et sans marche");
}

TEST_CASE(NKSFXCoreRender, R4_Seam) {
	ASSERT_TRUE_MSG(Read(kLoop), "la recette du banc se lit");
	for (uint32 seed = 1u; seed <= 5u; ++seed) {
		sfx::NkSfxRenderSettings settings;
		settings.seed = seed;
		const NkRendered loop(gRecipe, settings);
		settings.extraWarmup = 1u;
		const NkRendered warmer(gRecipe, settings);
		const float32 drift = LargestGap(loop.sample, warmer.sample);

		// Le même son coupé au hasard : sa fin ne rejoint pas son début.
		audio::NkAudioSample cut = loop.sample;
		cut.frameCount = cut.frameCount * 2u / 3u;
		const sfx::NkSfxMeasure broken = sfx::NkSfxMeasureSample(cut);
		NkPrintfOutput("[R4] graine %u : couture %.3f, coupé ailleurs %.1f, un tour de plus change %.6f\n", seed,
					   static_cast<float64>(loop.measure.seamRatio), static_cast<float64>(broken.seamRatio),
					   static_cast<float64>(drift));
		ASSERT_TRUE_MSG(loop.done && loop.sample.frameCount == 72000u, "la boucle dure exactement sa durée");
		ASSERT_TRUE_MSG(loop.measure.seamRatio <= 1.5f, "la couture ne casse pas plus que le son");
		ASSERT_TRUE_MSG(drift < 0.0002f, "le tour gardé est le régime établi");
		ASSERT_TRUE_MSG(broken.seamRatio > 3.f, "NÉGATIF : une coupe ailleurs se voit");
	}
}

TEST_CASE(NKSFXCoreRender, R5_Parameters) {
	const char text[] = "nksfx 1\n"
						"recette nom=pilote duree=1 boucle=oui\n"
						"parametre nom=vitesse min=0 max=1 defaut=0\n"
						"couche nom=ton type=ton volume=-6\n"
						"ton frequence=200\n"
						"pilote parametre=vitesse cible=hauteur cles=0:0,1:24\n"
						"fin\n";
	ASSERT_TRUE_MSG(Read(text), "la recette du banc se lit");
	sfx::NkSfxRenderSettings settings;
	const NkRendered slow(gRecipe, settings);
	sfx::NkSfxParameterValue value = Set("vitesse", 1.f);
	settings.parameters = &value;
	settings.parameterCount = 1u;
	const NkRendered fast(gRecipe, settings);
	value = Set("vitesse", 50.f);
	const NkRendered beyond(gRecipe, settings);
	NkPrintfOutput("[R5] clarté : %.1f Hz à 0, %.1f Hz à 1\n", static_cast<float64>(slow.measure.brightnessHz),
				   static_cast<float64>(fast.measure.brightnessHz));
	ASSERT_TRUE_MSG(slow.measure.brightnessHz > 198.f && slow.measure.brightnessHz < 202.f, "200 Hz sans réglage");
	ASSERT_TRUE_MSG(fast.measure.brightnessHz > 797.f && fast.measure.brightnessHz < 803.f,
					"deux octaves plus haut à 1");
	ASSERT_TRUE_MSG(beyond.measure.fingerprint == fast.measure.fingerprint, "au-delà du maximum, c'est le maximum");

	value.value = 0.f;
	value.endValue = 1.f;
	const NkRendered moving(gRecipe, settings);
	ASSERT_TRUE_MSG(!moving.done && moving.report.reason[0] != '\0', "un paramètre ne bouge pas pendant une boucle");
	settings.passageDuration = 2.f;
	const NkRendered passage(gRecipe, settings);
	const sfx::NkSfxMeasure whole = passage.measure;
	ASSERT_TRUE_MSG(passage.done && passage.sample.frameCount == 96000u && whole.brightnessHz > 300.f &&
						whole.brightnessHz < 700.f,
					"il bouge pendant un passage, entre les deux hauteurs");
	value = Set("vent", 1.f);
	const NkRendered unknown(gRecipe, settings);
	ASSERT_TRUE_MSG(!unknown.done && unknown.report.reason[0] != '\0', "un paramètre inconnu est refusé");
}

TEST_CASE(NKSFXCoreRender, R6_Recording) {
	ASSERT_TRUE_MSG(NkDirectory::Exists(kFolder) || NkDirectory::CreateRecursive(kFolder), "le dossier du banc existe");
	audio::NkAudioSample tone =
		audio::NkAudioGenerator::GenerateTone(300.f, 0.5f, audio::NkWaveformType::NK_WaveformType_Sine, 44100, 0.5f);
	char path[256];
	NkSnprintf(path, sizeof(path), "%s/r6_ton.wav", kFolder);
	ASSERT_TRUE_MSG(audio::NkAudioLoader::SaveWAV(path, tone), "l'enregistrement du banc s'écrit");
	audio::NkAudioLoader::Free(tone);

	const char text[] = "nksfx 1\n"
						"recette nom=lecture duree=0.4\n"
						"couche nom=ton type=echantillon duree=0.4 volume=0\n"
						"echantillon fichier=r6_ton.wav vitesse=1.5\n"
						"fin\n";
	ASSERT_TRUE_MSG(Read(text), "la recette du banc se lit");
	sfx::NkSfxRenderSettings settings;
	settings.directory = kFolder;
	// 0,5 s lue une fois et demie plus vite dure 0,33 s : la fin est silencieuse, les passages par zéro s'y arrêtent.
	const NkRendered played(gRecipe, settings);
	const float32 expected = 450.f * (0.5f / 1.5f) / 0.4f;
	NkPrintfOutput("[R6] clarté %.1f Hz (attendu %.1f)\n", static_cast<float64>(played.measure.brightnessHz),
				   static_cast<float64>(expected));
	ASSERT_TRUE_MSG(played.done && played.measure.brightnessHz > expected - 6.f &&
						played.measure.brightnessHz < expected + 6.f,
					"44,1 kHz dans un son à 48 kHz, à la vitesse demandée");
	settings.directory = "nulle/part";
	const NkRendered missing(gRecipe, settings);
	NkPrintfOutput("[R6] absent : %s\n", missing.report.reason);
	ASSERT_TRUE_MSG(!missing.done && missing.report.reason[0] != '\0', "un fichier absent est une erreur dite");
}

TEST_CASE(NKSFXCoreRender, R7_Presets) {
	uint32 wrong = 0u;
	for (const char *name : kPresets) {
		char path[256];
		NkSnprintf(path, sizeof(path), "Kernel/Runtime/NKSFXCore/presets/%s.nksfx", name);
		const NkString text = NkFile::ReadAllText(path);
		sfx::NkSfxFormatError error;
		if (!sfx::NkSfxReadText(text.CStr(), text.Size(), gRecipe, &error)) {
			NkPrintfOutput("[R7] %s:%u : %s\n", path, error.line, error.reason);
			++wrong;
			continue;
		}
		uint64 previous = 0u;
		for (uint32 seed = 1u; seed <= 3u; ++seed) {
			const NkRendered once(seed);
			const NkRendered twice(seed);
			const sfx::NkSfxMeasure &m = once.measure;
			const bool same = once.done && m.fingerprint == twice.measure.fingerprint && m.fingerprint != previous;
			const bool level = m.peakDb < -1.f && m.peakDb > -30.f && once.report.reductionDb == 0.f;
			const bool edges = gRecipe.loop ? m.seamRatio <= 1.5f : m.firstSample < 0.001f && m.lastSample < 0.001f;
			const bool centered = m.meanOffset < 0.003f;
			if (!same || !level || !edges || !centered) {
				++wrong;
				NkPrintfOutput(
					"[R7] %s graine %u : bits %d, niveau %d (%.2f dB, retiré %.2f), bords %d (couture %.2f), "
					"centré %d (%.4f) %s\n",
					name, seed, same ? 1 : 0, level ? 1 : 0, static_cast<float64>(m.peakDb),
					static_cast<float64>(once.report.reductionDb), edges ? 1 : 0, static_cast<float64>(m.seamRatio),
					centered ? 1 : 0, static_cast<float64>(m.meanOffset), once.report.reason);
			}
			previous = m.fingerprint;
		}
	}
	NkPrintfOutput("[R7] vingt recettes, trois graines : %u fautes\n", wrong);
	ASSERT_TRUE_MSG(wrong == 0u, "les vingt recettes livrées sont propres");
}
