/**
 * @file NkSfxTool.cpp
 * @brief L'outil en ligne de commande des sons : une recette, une graine et des paramètres vers un fichier WAV.
 * @details Il ne joue aucun son : il écrit des fichiers et dit ce qu'il a mesuré. Codes de sortie : 0 si tout est fait,
 *          1 si une recette ou un rendu échoue, 2 si la commande est mal écrite.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKContainers/String/NkString.h"
#include "NKContainers/String/NkStringAlgorithms.h"
#include "NKCore/Text/NkOutput.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkFile.h"
#include "NKSFXCore/NkSfxFormat.h"
#include "NKSFXCore/NkSfxMeasure.h"
#include "NKSFXCore/NkSfxRender.h"
#include "NKTime/NkChrono.h"

using namespace nkentseu;

namespace {

	constexpr uint32 PATH_MAX_BYTES = 1024u;

	/// Ce que la ligne de commande demande.
	struct NkSfxCommand {
			const char *words[3] = {};										 ///< l'action, la recette, la sortie
			uint32 wordCount = 0u;											 ///< les mots lus
			uint32 seed = 1u;												 ///< la première graine
			uint32 count = 10u;												 ///< le nombre de variantes
			float32 passage = 0.f;											 ///< la durée d'un passage, ou 0
			sfx::NkSfxParameterValue parameters[sfx::NK_SFX_PARAMETERS_MAX]; ///< les paramètres réglés
			uint32 parameterCount = 0u;										 ///< leur nombre
	};

	/// Le rappel des commandes.
	int32 Usage() {
		NkPuts("NkSfxTool : des recettes de sons (.nksfx) vers des fichiers WAV. Aucun son n'est joué.\n"
			   "  render <recette> <sortie.wav> [--seed N] [--param nom=valeur[:fin]] [--passage secondes]\n"
			   "  variants <recette> <dossier> [--count 10] [--seed N] [--param nom=valeur]\n"
			   "  check <recette>\n"
			   "  canonical <recette> <sortie.nksfx>\n"
			   "--param nom=debut:fin fait varier un paramètre pendant un passage.");
		return 2;
	}

	/// Vrai si deux mots sont égaux.
	bool Same(const char *a, const char *b) {
		return NkStringView(a) == NkStringView(b);
	}

	/// Un entier de la ligne de commande.
	bool ParseCount(const char *text, uint32 &output) {
		uint64 value = 0u;
		if (!string::NkParseUInt64(NkStringView(text), value) || value > 0xFFFFFFFFull) {
			return false;
		}
		output = static_cast<uint32>(value);
		return true;
	}

	/// « nom=valeur » ou « nom=debut:fin ».
	bool ParseParameter(const char *text, sfx::NkSfxParameterValue &output) {
		uint32 n = 0u;
		while (text[n] != '\0' && text[n] != '=') {
			if (n + 1u >= sfx::NK_SFX_NAME_MAX) {
				return false;
			}
			output.name[n] = text[n];
			++n;
		}
		if (n == 0u || text[n] != '=') {
			return false;
		}
		output.name[n] = '\0';
		const char *value = text + n + 1u;
		uint32 split = 0u;
		while (value[split] != '\0' && value[split] != ':') {
			++split;
		}
		if (!string::NkParseFloat(NkStringView(value, split), output.value)) {
			return false;
		}
		output.endValue = output.value;
		return value[split] == '\0' || string::NkParseFloat(NkStringView(value + split + 1u), output.endValue);
	}

	/// Lit la ligne de commande entière ; faux à la première chose qui n'est pas comprise.
	bool ParseCommand(int argc, char **argv, NkSfxCommand &command) {
		for (int i = 1; i < argc; ++i) {
			const char *word = argv[i];
			if (word[0] != '-' || word[1] != '-') {
				if (command.wordCount >= 3u) {
					return false;
				}
				command.words[command.wordCount] = word;
				++command.wordCount;
				continue;
			}
			if (i + 1 >= argc) {
				return false;
			}
			++i;
			const char *value = argv[i];
			bool understood = false;
			if (Same(word, "--seed")) {
				understood = ParseCount(value, command.seed);
			} else if (Same(word, "--count")) {
				understood = ParseCount(value, command.count) && command.count >= 1u && command.count <= 1000u;
			} else if (Same(word, "--passage")) {
				understood = string::NkParseFloat(NkStringView(value), command.passage) && command.passage > 0.f;
			} else if (Same(word, "--param") && command.parameterCount < sfx::NK_SFX_PARAMETERS_MAX) {
				understood = ParseParameter(value, command.parameters[command.parameterCount]);
				++command.parameterCount;
			}
			if (!understood) {
				NkFprintf(NkStdStream::NK_StdStream_Error, "argument refusé : %s %s\n", word, value);
				return false;
			}
		}
		return command.wordCount >= 2u;
	}

	/// Lit une recette ; en cas d'échec, dit le fichier, la ligne et la raison.
	bool LoadRecipe(const char *path, sfx::NkSfxRecipe &recipe) {
		if (!NkFile::Exists(path)) {
			NkFprintf(NkStdStream::NK_StdStream_Error, "%s : fichier introuvable\n", path);
			return false;
		}
		const NkVector<nk_uint8> bytes = NkFile::ReadAllBytes(path);
		sfx::NkSfxFormatError error;
		if (!sfx::NkSfxReadText(reinterpret_cast<const char *>(bytes.Data()), bytes.Size(), recipe, &error)) {
			NkFprintf(NkStdStream::NK_StdStream_Error, "%s:%u : %s\n", path, error.line, error.reason);
			return false;
		}
		return true;
	}

	/// Le dossier d'un chemin ; « . » s'il n'en a pas.
	void DirectoryOf(const char *path, char *output) {
		NkSnprintf(output, PATH_MAX_BYTES, "%s", path);
		uint32 cut = 0u;
		for (uint32 i = 0u; output[i] != '\0'; ++i) {
			if (output[i] == '/' || output[i] == '\\') {
				cut = i;
			}
		}
		if (cut == 0u) {
			output[cut] = '.';
			++cut;
		}
		output[cut] = '\0';
	}

	/// Rend une variante dans un fichier et écrit ses mesures sur une ligne.
	bool RenderTo(const sfx::NkSfxRecipe &recipe, const NkSfxCommand &command, uint32 seed, const char *output) {
		char directory[PATH_MAX_BYTES];
		DirectoryOf(command.words[1], directory);
		sfx::NkSfxRenderSettings settings;
		settings.seed = seed;
		settings.parameters = command.parameters;
		settings.parameterCount = command.parameterCount;
		settings.directory = directory;
		settings.passageDuration = command.passage;

		audio::NkAudioSample sample;
		sfx::NkSfxRenderReport report;
		const NkChrono chrono;
		const bool rendered = sfx::NkSfxRender(recipe, settings, sample, &report);
		const float64 milliseconds = chrono.Elapsed().milliseconds;
		if (!rendered) {
			NkFprintf(NkStdStream::NK_StdStream_Error, "%s : %s\n", recipe.name, report.reason);
			return false;
		}
		const sfx::NkSfxMeasure measure = sfx::NkSfxMeasureSample(sample);
		const bool saved = audio::NkAudioLoader::SaveWAV(output, sample);
		NkPrintfOutput("%-20s graine %-4u %6.2f s  crête %6.2f dB (plafond -%.2f)  moyen %6.1f dB  clarté %5.0f Hz  "
					   "couture %.2f  rendu %7.1f ms  empreinte %016llx\n",
					   recipe.name, seed, static_cast<float64>(sample.GetDuration()),
					   static_cast<float64>(measure.peakDb), static_cast<float64>(report.reductionDb),
					   static_cast<float64>(measure.rmsDb), static_cast<float64>(measure.brightnessHz),
					   recipe.loop && command.passage <= 0.f ? static_cast<float64>(measure.seamRatio) : 0.,
					   milliseconds, static_cast<unsigned long long>(measure.fingerprint));
		audio::NkAudioLoader::Free(sample);
		if (!saved) {
			NkFprintf(NkStdStream::NK_StdStream_Error, "%s : écriture impossible\n", output);
		}
		return saved;
	}

	/// Écrit les variantes d'une recette : <dossier>/<nom>_01.wav, _02.wav...
	bool RenderVariants(const sfx::NkSfxRecipe &recipe, const NkSfxCommand &command) {
		if (!NkDirectory::Exists(command.words[2]) && !NkDirectory::CreateRecursive(command.words[2])) {
			NkFprintf(NkStdStream::NK_StdStream_Error, "%s : dossier impossible à créer\n", command.words[2]);
			return false;
		}
		for (uint32 v = 0u; v < command.count; ++v) {
			char output[PATH_MAX_BYTES];
			NkSnprintf(output, sizeof(output), "%s/%s_%02u.wav", command.words[2], recipe.name, v + 1u);
			if (!RenderTo(recipe, command, command.seed + v, output)) {
				return false;
			}
		}
		return true;
	}

} // namespace

/// Le point d'entrée de l'outil.
int main(int argc, char **argv) {
	NkSfxCommand command;
	if (!ParseCommand(argc, argv, command)) {
		return Usage();
	}
	static sfx::NkSfxRecipe sRecipe;
	const char *action = command.words[0];
	const bool needsOutput = !Same(action, "check");
	if (needsOutput && command.wordCount < 3u) {
		return Usage();
	}
	if (!LoadRecipe(command.words[1], sRecipe)) {
		return 1;
	}
	bool done = false;
	if (Same(action, "render")) {
		done = RenderTo(sRecipe, command, command.seed, command.words[2]);
	} else if (Same(action, "variants")) {
		done = RenderVariants(sRecipe, command);
	} else if (Same(action, "canonical")) {
		NkString text;
		done = sfx::NkSfxWriteText(sRecipe, text) && NkFile::WriteAllText(command.words[2], text.CStr());
	} else if (Same(action, "check")) {
		NkPrintfOutput("%s : recette juste, %u couches, %u paramètres\n", sRecipe.name, sRecipe.layerCount,
					   sRecipe.parameterCount);
		done = true;
	} else {
		return Usage();
	}
	return done ? 0 : 1;
}
