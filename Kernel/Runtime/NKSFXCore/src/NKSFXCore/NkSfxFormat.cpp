/**
 * @file NkSfxFormat.cpp
 * @brief L'écriture et la lecture du texte .nksfx, par une seule table des champs (voir NkSfxFormat.h).
 * @details La table (section, clé, genre, décalage, bornes) sert à l'écriture ET à la lecture : un champ ajouté est
 * écrit et lu, et ses bornes valent des deux côtés. Un réel s'écrit avec le décimal le plus court, de 6 à 9 chiffres,
 *          qui se relit au bit près.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKSFXCore/NkSfxFormat.h"

#include "NKContainers/String/NkStringAlgorithms.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKSFXCore/NkSfxMutation.h"

namespace nkentseu {
	namespace sfx {

		namespace {

			// -----------------------------------------------------------------
			// La table des champs
			// -----------------------------------------------------------------

			/// Ce qu'une valeur est, et donc comment elle se lit et s'écrit.
			enum class NkFieldKind : uint8 {
				NK_FieldKind_Real,
				NK_FieldKind_Integer,
				NK_FieldKind_Boolean,
				NK_FieldKind_Name,
				NK_FieldKind_Path,
				NK_FieldKind_Choice,
				NK_FieldKind_Keys,
				NK_FieldKind_Ratios
			};

			/// Comment une section se répète.
			enum class NkSectionRule : uint8 {
				NK_SectionRule_Always,	 ///< toujours écrite, au plus une fois
				NK_SectionRule_Optional, ///< écrite si son drapeau « present » est vrai
				NK_SectionRule_Repeated, ///< un tableau et son compte
				NK_SectionRule_Source	 ///< écrite si elle est la source de la couche
			};

			/// Les mots d'une énumération, rangés par valeur.
			struct NkWords {
					const char *const *words;
					uint32 count;
			};

			/// Un champ : sa clé, son genre, où il vit dans sa section, et ses bornes.
			struct NkField {
					const char *key;
					NkFieldKind kind;
					uint32 offset;
					float64 minimum;
					float64 maximum;
					NkWords words;
			};

			/// Une section : son mot, sa règle, où elle vit dans la recette ou la couche, et ses champs.
			struct NkSection {
					const char *keyword;
					bool inLayer;
					NkSectionRule rule;
					uint32 offset;	///< le début de la section (ou du tableau)
					uint32 control; ///< le drapeau, le compte, ou la valeur de NkSfxSource, selon la règle
					uint32 stride;	///< la taille d'un élément répété
					uint32 maximum; ///< le plus d'éléments répétés
					const NkField *fields;
					uint32 fieldCount;
			};

			const char *const kSources[] = {"ton", "bruit", "grains", "modes", "echantillon"};
			const char *const kWaves[] = {"sinus", "triangle", "scie", "impulsion"};
			const char *const kColors[] = {"blanc", "rose", "brun"};
			const char *const kTargets[] = {"hauteur", "volume", "filtre", "debit"};
			const char *const kWobbles[] = {"sinus", "hasard"};
			const char *const kFilters[] = {"passe-bas", "passe-haut",	  "passe-bande",  "coupe-bande",
											"cloche",	 "etagere-basse", "etagere-haute"};
			const char *const kDrives[] = {"douce", "dure", "rugueuse", "chaude"};
			const char *const kModes[] = {"palier", "lineaire", "lisse"};

#define NK_SFX_COUNT(table) static_cast<uint32>(sizeof(table) / sizeof((table)[0]))
#define NK_SFX_AT(type, member) static_cast<uint32>(__builtin_offsetof(type, member))
#define NK_SFX_REAL(key, type, member, low, high)                                                                      \
	{key, NkFieldKind::NK_FieldKind_Real, NK_SFX_AT(type, member), low, high, {nullptr, 0u}}
#define NK_SFX_INTEGER(key, type, member, low, high)                                                                   \
	{key, NkFieldKind::NK_FieldKind_Integer, NK_SFX_AT(type, member), low, high, {nullptr, 0u}}
#define NK_SFX_CHOICE(key, type, member, table)                                                                        \
	{                                                                                                                  \
		key, NkFieldKind::NK_FieldKind_Choice, NK_SFX_AT(type, member), 0., 0., {                                      \
			table, NK_SFX_COUNT(table)                                                                                 \
		}                                                                                                              \
	}
#define NK_SFX_OTHER(key, kind, type, member) {key, NkFieldKind::kind, NK_SFX_AT(type, member), 0., 0., {nullptr, 0u}}

			const NkField kRecipeFields[] = {NK_SFX_OTHER("nom", NK_FieldKind_Name, NkSfxRecipe, name),
											 NK_SFX_INTEGER("graine", NkSfxRecipe, seed, 0., 4294967295.),
											 NK_SFX_REAL("duree", NkSfxRecipe, duration, 0.01, 120.),
											 NK_SFX_OTHER("boucle", NK_FieldKind_Boolean, NkSfxRecipe, loop),
											 NK_SFX_INTEGER("canaux", NkSfxRecipe, channels, 1., 2.),
											 NK_SFX_INTEGER("frequence", NkSfxRecipe, sampleRate, 8000., 192000.),
											 NK_SFX_REAL("gain", NkSfxRecipe, gain, -80., 40.),
											 NK_SFX_REAL("plafond", NkSfxRecipe, ceiling, -24., -1.)};
			const NkField kVariationFields[] = {NK_SFX_REAL("hauteur", NkSfxVariation, pitch, 0., 24.),
												NK_SFX_REAL("volume", NkSfxVariation, volume, 0., 24.)};
			const NkField kParameterFields[] = {NK_SFX_OTHER("nom", NK_FieldKind_Name, NkSfxParameter, name),
												NK_SFX_REAL("min", NkSfxParameter, minimum, -1e6, 1e6),
												NK_SFX_REAL("max", NkSfxParameter, maximum, -1e6, 1e6),
												NK_SFX_REAL("defaut", NkSfxParameter, defaultValue, -1e6, 1e6)};
			const NkField kLayerFields[] = {NK_SFX_OTHER("nom", NK_FieldKind_Name, NkSfxLayer, name),
											NK_SFX_CHOICE("type", NkSfxLayer, source, kSources),
											NK_SFX_REAL("debut", NkSfxLayer, start, 0., 120.),
											NK_SFX_REAL("duree", NkSfxLayer, duration, 0.001, 120.),
											NK_SFX_REAL("volume", NkSfxLayer, volume, -100., 40.),
											NK_SFX_REAL("cote", NkSfxLayer, pan, -1., 1.),
											NK_SFX_REAL("largeur", NkSfxLayer, width, 0., 1.),
											NK_SFX_INTEGER("graine", NkSfxLayer, seed, 0., 4294967295.)};
			const NkField kToneFields[] = {NK_SFX_CHOICE("forme", NkSfxTone, wave, kWaves),
										   NK_SFX_REAL("frequence", NkSfxTone, frequency, 1., 20000.),
										   NK_SFX_REAL("largeur", NkSfxTone, pulseWidth, 0.01, 0.99),
										   NK_SFX_REAL("phase", NkSfxTone, phase, 0., 1.),
										   NK_SFX_REAL("rapport", NkSfxTone, fmRatio, 0.01, 64.),
										   NK_SFX_REAL("indice", NkSfxTone, fmIndex, 0., 32.)};
			const NkField kNoiseFields[] = {NK_SFX_CHOICE("couleur", NkSfxNoise, color, kColors)};
			const NkField kGrainFields[] = {NK_SFX_REAL("debit", NkSfxGrains, rate, 0.05, 5000.),
											NK_SFX_REAL("regularite", NkSfxGrains, regularity, 0., 1.),
											NK_SFX_REAL("frequenceMin", NkSfxGrains, minFrequency, 1., 20000.),
											NK_SFX_REAL("frequenceMax", NkSfxGrains, maxFrequency, 1., 20000.),
											NK_SFX_REAL("chuteMin", NkSfxGrains, minDecay, 0.0001, 2.),
											NK_SFX_REAL("chuteMax", NkSfxGrains, maxDecay, 0.0001, 2.),
											NK_SFX_REAL("attaque", NkSfxGrains, attack, 0., 1.),
											NK_SFX_REAL("souffle", NkSfxGrains, noise, 0., 1.),
											NK_SFX_REAL("glisse", NkSfxGrains, sweep, -48., 48.),
											NK_SFX_REAL("ecart", NkSfxGrains, levelSpread, 0., 60.),
											NK_SFX_INTEGER("tour", NkSfxGrains, cycle, 1., 64.),
											NK_SFX_REAL("inegalite", NkSfxGrains, cycleSpread, 0., 1.)};
			const NkField kModeFields[] = {NK_SFX_REAL("frequence", NkSfxModes, frequency, 1., 20000.),
										   NK_SFX_INTEGER("nombre", NkSfxModes, count, 1., 64.),
										   NK_SFX_REAL("etendue", NkSfxModes, span, 0., 10.),
										   NK_SFX_REAL("pente", NkSfxModes, slope, -48., 24.),
										   NK_SFX_REAL("chute", NkSfxModes, decay, 0.0005, 20.),
										   NK_SFX_REAL("penteChute", NkSfxModes, decaySlope, 0., 3.),
										   NK_SFX_REAL("desaccord", NkSfxModes, detune, 0., 12.),
										   NK_SFX_REAL("attaque", NkSfxModes, attack, 0., 1.),
										   {"rapports",
											NkFieldKind::NK_FieldKind_Ratios,
											NK_SFX_AT(NkSfxModes, ratioCount),
											0.01,
											1000.,
											{nullptr, 0u}}};
			const NkField kSampleFields[] = {NK_SFX_OTHER("fichier", NK_FieldKind_Path, NkSfxSample, path),
											 NK_SFX_REAL("vitesse", NkSfxSample, speed, 0.05, 20.)};
			const NkField kEnvelopeFields[] = {NK_SFX_REAL("attaque", NkSfxEnvelope, attack, 0., 120.),
											   NK_SFX_REAL("chute", NkSfxEnvelope, decay, 0., 120.),
											   NK_SFX_REAL("soutien", NkSfxEnvelope, sustain, 0., 1.),
											   NK_SFX_REAL("relache", NkSfxEnvelope, release, 0., 120.)};
			const NkField kJitterFields[] = {
				NK_SFX_REAL("hauteur", NkSfxJitter, pitch, 0., 48.),
				NK_SFX_REAL("volume", NkSfxJitter, volume, 0., 48.), NK_SFX_REAL("filtre", NkSfxJitter, filter, 0., 8.),
				NK_SFX_REAL("debit", NkSfxJitter, rate, 0., 4.), NK_SFX_REAL("debut", NkSfxJitter, start, 0., 10.)};
			const NkField kDistortionFields[] = {NK_SFX_CHOICE("type", NkSfxDistortion, kind, kDrives),
												 NK_SFX_REAL("force", NkSfxDistortion, drive, 0.01, 200.),
												 NK_SFX_REAL("sortie", NkSfxDistortion, output, 0., 4.)};
			const NkField kFilterFields[] = {NK_SFX_CHOICE("type", NkSfxFilter, kind, kFilters),
											 NK_SFX_REAL("frequence", NkSfxFilter, frequency, 10., 20000.),
											 NK_SFX_REAL("q", NkSfxFilter, q, 0.05, 60.),
											 NK_SFX_REAL("gain", NkSfxFilter, gain, -40., 40.)};
			const NkField kCurveFields[] = {
				NK_SFX_CHOICE("cible", NkSfxLifeCurve, target, kTargets),
				NK_SFX_CHOICE("mode", NkSfxLifeCurve, curve.mode, kModes),
				{"cles", NkFieldKind::NK_FieldKind_Keys, NK_SFX_AT(NkSfxLifeCurve, curve), 0., 1., {nullptr, 0u}}};
			const NkField kOscillationFields[] = {NK_SFX_CHOICE("cible", NkSfxOscillation, target, kTargets),
												  NK_SFX_CHOICE("forme", NkSfxOscillation, shape, kWobbles),
												  NK_SFX_REAL("frequence", NkSfxOscillation, frequency, 0.01, 2000.),
												  NK_SFX_REAL("profondeur", NkSfxOscillation, depth, 0., 96.)};
			const NkField kDriverFields[] = {
				NK_SFX_OTHER("parametre", NK_FieldKind_Name, NkSfxDriver, parameter),
				NK_SFX_CHOICE("cible", NkSfxDriver, target, kTargets),
				NK_SFX_CHOICE("mode", NkSfxDriver, curve.mode, kModes),
				{"cles", NkFieldKind::NK_FieldKind_Keys, NK_SFX_AT(NkSfxDriver, curve), -1e6, 1e6, {nullptr, 0u}}};
			const NkField kEqualizerFields[] = {
				NK_SFX_REAL("grave", NkSfxEqualizer, lowGain, -40., 40.),
				NK_SFX_REAL("milieu", NkSfxEqualizer, midGain, -40., 40.),
				NK_SFX_REAL("aigu", NkSfxEqualizer, highGain, -40., 40.),
				NK_SFX_REAL("frequenceGrave", NkSfxEqualizer, lowFrequency, 10., 20000.),
				NK_SFX_REAL("frequenceMilieu", NkSfxEqualizer, midFrequency, 10., 20000.),
				NK_SFX_REAL("frequenceAigu", NkSfxEqualizer, highFrequency, 10., 20000.),
				NK_SFX_REAL("q", NkSfxEqualizer, midQ, 0.05, 60.)};
			const NkField kChorusFields[] = {NK_SFX_REAL("vitesse", NkSfxChorus, rate, 0.01, 20.),
											 NK_SFX_REAL("profondeur", NkSfxChorus, depth, 0.0001, 0.03),
											 NK_SFX_REAL("retour", NkSfxChorus, feedback, 0., 0.9),
											 NK_SFX_REAL("melange", NkSfxChorus, mix, 0., 1.)};
			const NkField kEchoFields[] = {NK_SFX_REAL("temps", NkSfxEcho, time, 0.001, 5.),
										   NK_SFX_REAL("retour", NkSfxEcho, feedback, 0., 0.9),
										   NK_SFX_REAL("melange", NkSfxEcho, mix, 0., 1.)};
			const NkField kCompressorFields[] = {NK_SFX_REAL("seuil", NkSfxCompressor, threshold, -80., 0.),
												 NK_SFX_REAL("rapport", NkSfxCompressor, ratio, 1., 100.),
												 NK_SFX_REAL("attaque", NkSfxCompressor, attack, 0.01, 1000.),
												 NK_SFX_REAL("relache", NkSfxCompressor, release, 0.1, 5000.),
												 NK_SFX_REAL("gain", NkSfxCompressor, makeup, -40., 40.)};
			const NkField kReverbFields[] = {NK_SFX_REAL("salle", NkSfxReverb, room, 0., 0.97),
											 NK_SFX_REAL("etouffement", NkSfxReverb, damping, 0., 1.),
											 NK_SFX_REAL("avance", NkSfxReverb, preDelay, 0., 0.5),
											 NK_SFX_REAL("niveau", NkSfxReverb, level, 0., 2.)};

/// Une section toujours écrite, une section à drapeau, un tableau et son compte, une source de couche.
#define NK_SFX_ALWAYS(word, inLayer, offset, fields)                                                                   \
	{word, inLayer, NkSectionRule::NK_SectionRule_Always, offset, 0u, 0u, 1u, fields, NK_SFX_COUNT(fields)}
#define NK_SFX_OPTIONAL(word, inLayer, owner, member, fields)                                                          \
	{word,                                                                                                             \
	 inLayer,                                                                                                          \
	 NkSectionRule::NK_SectionRule_Optional,                                                                           \
	 NK_SFX_AT(owner, member),                                                                                         \
	 NK_SFX_AT(owner, member.present),                                                                                 \
	 0u,                                                                                                               \
	 1u,                                                                                                               \
	 fields,                                                                                                           \
	 NK_SFX_COUNT(fields)}
#define NK_SFX_REPEATED(word, inLayer, owner, member, counter, type, most, fields)                                     \
	{word,                                                                                                             \
	 inLayer,                                                                                                          \
	 NkSectionRule::NK_SectionRule_Repeated,                                                                           \
	 NK_SFX_AT(owner, member),                                                                                         \
	 NK_SFX_AT(owner, counter),                                                                                        \
	 static_cast<uint32>(sizeof(type)),                                                                                \
	 most,                                                                                                             \
	 fields,                                                                                                           \
	 NK_SFX_COUNT(fields)}
#define NK_SFX_SOURCE(word, member, value, fields)                                                                     \
	{word,                                                                                                             \
	 true,                                                                                                             \
	 NkSectionRule::NK_SectionRule_Source,                                                                             \
	 NK_SFX_AT(NkSfxLayer, member),                                                                                    \
	 static_cast<uint32>(NkSfxSource::value),                                                                          \
	 0u,                                                                                                               \
	 1u,                                                                                                               \
	 fields,                                                                                                           \
	 NK_SFX_COUNT(fields)}

			/// L'ordre de cette table est l'ordre canonique du texte. « couche » ouvre une couche, « fin » la clôt.
			const NkSection kSections[] = {
				NK_SFX_ALWAYS("recette", false, 0u, kRecipeFields),
				NK_SFX_ALWAYS("variation", false, NK_SFX_AT(NkSfxRecipe, variation), kVariationFields),
				NK_SFX_REPEATED("parametre", false, NkSfxRecipe, parameters, parameterCount, NkSfxParameter,
								NK_SFX_PARAMETERS_MAX, kParameterFields),
				NK_SFX_ALWAYS("couche", true, 0u, kLayerFields),
				NK_SFX_SOURCE("ton", tone, NK_SfxSource_Tone, kToneFields),
				NK_SFX_SOURCE("bruit", noise, NK_SfxSource_Noise, kNoiseFields),
				NK_SFX_SOURCE("grains", grains, NK_SfxSource_Grains, kGrainFields),
				NK_SFX_SOURCE("modes", modes, NK_SfxSource_Modes, kModeFields),
				NK_SFX_SOURCE("echantillon", sample, NK_SfxSource_Sample, kSampleFields),
				NK_SFX_ALWAYS("enveloppe", true, NK_SFX_AT(NkSfxLayer, envelope), kEnvelopeFields),
				NK_SFX_ALWAYS("hasard", true, NK_SFX_AT(NkSfxLayer, jitter), kJitterFields),
				NK_SFX_OPTIONAL("saturation", true, NkSfxLayer, distortion, kDistortionFields),
				NK_SFX_REPEATED("filtre", true, NkSfxLayer, filters, filterCount, NkSfxFilter, NK_SFX_FILTERS_MAX,
								kFilterFields),
				NK_SFX_REPEATED("courbe", true, NkSfxLayer, curves, curveCount, NkSfxLifeCurve, NK_SFX_CURVES_MAX,
								kCurveFields),
				NK_SFX_REPEATED("ondulation", true, NkSfxLayer, oscillations, oscillationCount, NkSfxOscillation,
								NK_SFX_WAVES_MAX, kOscillationFields),
				NK_SFX_REPEATED("pilote", true, NkSfxLayer, drivers, driverCount, NkSfxDriver, NK_SFX_DRIVERS_MAX,
								kDriverFields),
				NK_SFX_OPTIONAL("saturation", false, NkSfxRecipe, distortion, kDistortionFields),
				NK_SFX_OPTIONAL("egaliseur", false, NkSfxRecipe, equalizer, kEqualizerFields),
				NK_SFX_OPTIONAL("choeur", false, NkSfxRecipe, chorus, kChorusFields),
				NK_SFX_OPTIONAL("echo", false, NkSfxRecipe, echo, kEchoFields),
				NK_SFX_OPTIONAL("compresseur", false, NkSfxRecipe, compressor, kCompressorFields),
				NK_SFX_OPTIONAL("reverberation", false, NkSfxRecipe, reverb, kReverbFields)};
			constexpr uint32 kSectionCount = NK_SFX_COUNT(kSections);
			constexpr uint32 kRecipeSection = 0u; ///< le rang de « recette »
			constexpr uint32 kLayerSection = 3u;  ///< le rang de « couche »

#undef NK_SFX_AT
#undef NK_SFX_REAL
#undef NK_SFX_INTEGER
#undef NK_SFX_CHOICE
#undef NK_SFX_OTHER
#undef NK_SFX_ALWAYS
#undef NK_SFX_OPTIONAL
#undef NK_SFX_REPEATED
#undef NK_SFX_SOURCE

			static_assert(kSectionCount <= 32u, "les sections deja lues tiennent sur 32 bits");

			// -----------------------------------------------------------------
			// Petits outils de texte
			// -----------------------------------------------------------------

			/// Un morceau du texte, sans copie.
			struct NkSlice {
					const char *data = nullptr;
					uint32 size = 0u;
			};

			/// La longueur citée dans un message : au-delà, un mot démesuré est coupé.
			int32 Quoted(const NkSlice &slice) noexcept {
				return slice.size < 40u ? static_cast<int32>(slice.size) : 40;
			}

			/// Vrai si le morceau est exactement ce mot.
			bool Equal(const NkSlice &slice, const char *word) noexcept {
				uint32 i = 0u;
				for (; i < slice.size; ++i) {
					if (word[i] == '\0' || word[i] != slice.data[i]) {
						return false;
					}
				}
				return word[i] == '\0';
			}

			/// Vrai si deux noms terminés par un zéro sont égaux.
			bool SameName(const char *a, const char *b) noexcept {
				while (*a != '\0' && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			/// Les bits d'un flottant, pour comparer au bit près.
			uint32 FloatToBits(float32 x) noexcept {
				union {
						float32 real;
						uint32 bits;
				} pun;

				pun.real = x;
				return pun.bits;
			}

			/// Un réel décimal. Le tri des caractères refuse ce que la lecture générale accepterait (« inf », « 0x1p3
			/// »).
			bool ReadReal(const NkSlice &slice, float32 &output) noexcept {
				if (slice.size == 0u || slice.size > 40u) {
					return false;
				}
				for (uint32 i = 0u; i < slice.size; ++i) {
					const char c = slice.data[i];
					const bool allowed =
						(c >= '0' && c <= '9') || c == '.' || c == '-' || c == '+' || c == 'e' || c == 'E';
					if (!allowed) {
						return false;
					}
				}
				return string::NkParseFloat(NkStringView(slice.data, slice.size), output);
			}

			/// Un entier de 1 à 10 chiffres, sur 32 bits.
			bool ReadInteger(const NkSlice &slice, uint32 &output) noexcept {
				if (slice.size == 0u || slice.size > 10u) {
					return false;
				}
				uint64 value = 0u;
				for (uint32 i = 0u; i < slice.size; ++i) {
					if (slice.data[i] < '0' || slice.data[i] > '9') {
						return false;
					}
					value = value * 10u + static_cast<uint64>(slice.data[i] - '0');
				}
				if (value > 0xFFFFFFFFull) {
					return false;
				}
				output = static_cast<uint32>(value);
				return true;
			}

			/// Copie un mot dans un champ ; faux s'il est vide ou trop long.
			bool CopyWord(const NkSlice &slice, char *output, uint32 capacity) noexcept {
				if (slice.size == 0u || slice.size >= capacity) {
					return false;
				}
				for (uint32 i = 0u; i < capacity; ++i) {
					output[i] = i < slice.size ? slice.data[i] : '\0';
				}
				return true;
			}

			/// Un chemin relatif qui reste dans le dossier de la recette : ni racine, ni lecteur, ni remontée.
			bool PathIsSafe(const NkSlice &slice) noexcept {
				if (slice.size == 0u || slice.data[0] == '/' || slice.data[0] == '\\') {
					return false;
				}
				for (uint32 i = 0u; i < slice.size; ++i) {
					if (slice.data[i] == ':') {
						return false;
					}
					if (slice.data[i] == '.' && i + 1u < slice.size && slice.data[i + 1u] == '.') {
						return false;
					}
				}
				return true;
			}

			// -----------------------------------------------------------------
			// La lecture
			// -----------------------------------------------------------------

			/// La lecture en cours : la recette, la ligne, ce qui a déjà été vu.
			struct NkReader {
					NkSfxRecipe *recipe = nullptr;
					NkSfxFormatError *error = nullptr;
					uint32 line = 0u;
					bool layerOpen = false;
					uint32 seenInRecipe = 0u; ///< un bit par section déjà lue
					uint32 seenInLayer = 0u;  ///< un bit par section déjà lue dans la couche ouverte
					bool lax = false;		  ///< contre-épreuve : ignorer une clé inconnue

					NkSfxLayer &Layer() noexcept {
						return recipe->layers[recipe->layerCount - 1u];
					}
			};

			/// Note la raison de l'échec et rend faux.
			template <typename... Args> bool Fail(NkReader &reader, const char *format, Args... args) noexcept {
				if (reader.error != nullptr) {
					reader.error->line = reader.line;
					NkSnprintf(reader.error->reason, sizeof(reader.error->reason), format, args...);
				}
				return false;
			}

			/// Note une raison sans valeur à citer et rend faux.
			bool Fail(NkReader &reader, const char *message) noexcept {
				return Fail(reader, "%s", message);
			}

			/// Le morceau suivant jusqu'au séparateur ; avance `rest` au-delà.
			NkSlice TakeUntil(NkSlice &rest, char separator) noexcept {
				NkSlice taken;
				taken.data = rest.data;
				while (taken.size < rest.size && rest.data[taken.size] != separator) {
					++taken.size;
				}
				const uint32 used = taken.size < rest.size ? taken.size + 1u : taken.size;
				rest.data += used;
				rest.size -= used;
				return taken;
			}

			/// Des clés « position:valeur », séparées par des virgules. Les bornes du champ portent sur la position.
			bool ReadKeys(NkReader &reader, const NkField &field, NkSlice value, NkSfxCurve &curve) noexcept {
				curve.count = 0u;
				while (value.size > 0u) {
					NkSlice item = TakeUntil(value, ',');
					const NkSlice position = TakeUntil(item, ':');
					if (curve.count >= NK_SFX_KEYS_MAX) {
						return Fail(reader, "courbe de plus de %u clés", NK_SFX_KEYS_MAX);
					}
					NkSfxKey &key = curve.keys[curve.count];
					if (!ReadReal(position, key.position) || !ReadReal(item, key.value)) {
						return Fail(reader, "clé illisible dans « %s » (attendu position:valeur)", field.key);
					}
					const bool inside = key.position >= field.minimum && key.position <= field.maximum;
					if (!inside) {
						return Fail(reader, "position %g hors de [%g, %g]", static_cast<float64>(key.position),
									field.minimum, field.maximum);
					}
					if (!(key.value >= -1e6f && key.value <= 1e6f)) {
						return Fail(reader, "valeur de clé hors de [-1e6, 1e6]");
					}
					++curve.count;
				}
				if (!NkSfxCurveValid(curve)) {
					return Fail(reader, "courbe vide, ou positions qui ne croissent pas");
				}
				return true;
			}

			/// Des rapports séparés par des virgules ; « aucun » pour une liste vide.
			bool ReadRatios(NkReader &reader, const NkField &field, NkSlice value, uint8 *address) noexcept {
				uint32 &count = *reinterpret_cast<uint32 *>(address);
				float32 *ratios = reinterpret_cast<float32 *>(
					address + (__builtin_offsetof(NkSfxModes, ratios) - __builtin_offsetof(NkSfxModes, ratioCount)));
				count = 0u;
				if (Equal(value, "aucun")) {
					return true;
				}
				while (value.size > 0u) {
					const NkSlice item = TakeUntil(value, ',');
					if (count >= NK_SFX_RATIOS_MAX) {
						return Fail(reader, "plus de %u rapports", NK_SFX_RATIOS_MAX);
					}
					float32 ratio = 0.f;
					if (!ReadReal(item, ratio) || !(ratio >= field.minimum && ratio <= field.maximum)) {
						return Fail(reader, "rapport illisible ou hors de [%g, %g]", field.minimum, field.maximum);
					}
					ratios[count] = ratio;
					++count;
				}
				if (count == 0u) {
					return Fail(reader, "liste de rapports vide (écrire « aucun »)");
				}
				return true;
			}

			/// Une valeur, selon le genre de son champ.
			bool ReadValue(NkReader &reader, const NkField &field, const NkSlice &value, uint8 *base) noexcept {
				uint8 *address = base + field.offset;
				switch (field.kind) {
					case NkFieldKind::NK_FieldKind_Real: {
						float32 real = 0.f;
						if (!ReadReal(value, real)) {
							return Fail(reader, "« %s » : nombre illisible « %.*s »", field.key, Quoted(value),
										value.data);
						}
						if (!(real >= static_cast<float32>(field.minimum) &&
							  real <= static_cast<float32>(field.maximum))) {
							return Fail(reader, "« %s » : %g hors de [%g, %g]", field.key, static_cast<float64>(real),
										field.minimum, field.maximum);
						}
						*reinterpret_cast<float32 *>(address) = real;
						return true;
					}
					case NkFieldKind::NK_FieldKind_Integer: {
						uint32 integer = 0u;
						if (!ReadInteger(value, integer)) {
							return Fail(reader, "« %s » : entier illisible « %.*s »", field.key, Quoted(value),
										value.data);
						}
						if (integer < field.minimum || integer > field.maximum) {
							return Fail(reader, "« %s » : %u hors de [%g, %g]", field.key, integer, field.minimum,
										field.maximum);
						}
						*reinterpret_cast<uint32 *>(address) = integer;
						return true;
					}
					case NkFieldKind::NK_FieldKind_Boolean: {
						const bool yes = Equal(value, "oui");
						if (!yes && !Equal(value, "non")) {
							return Fail(reader, "« %s » : attendu oui ou non", field.key);
						}
						*reinterpret_cast<bool *>(address) = yes;
						return true;
					}
					case NkFieldKind::NK_FieldKind_Name: {
						if (!CopyWord(value, reinterpret_cast<char *>(address), NK_SFX_NAME_MAX)) {
							return Fail(reader, "« %s » : nom vide ou de plus de %u octets", field.key,
										NK_SFX_NAME_MAX - 1u);
						}
						return true;
					}
					case NkFieldKind::NK_FieldKind_Path: {
						if (!PathIsSafe(value) ||
							!CopyWord(value, reinterpret_cast<char *>(address), NK_SFX_PATH_MAX)) {
							return Fail(reader, "« %s » : chemin vide, trop long, absolu ou qui remonte", field.key);
						}
						return true;
					}
					case NkFieldKind::NK_FieldKind_Choice: {
						for (uint32 i = 0u; i < field.words.count; ++i) {
							if (Equal(value, field.words.words[i])) {
								*address = static_cast<uint8>(i);
								return true;
							}
						}
						return Fail(reader, "« %s » : mot inconnu « %.*s »", field.key, Quoted(value), value.data);
					}
					case NkFieldKind::NK_FieldKind_Keys:
						return ReadKeys(reader, field, value, *reinterpret_cast<NkSfxCurve *>(address));
					case NkFieldKind::NK_FieldKind_Ratios:
						return ReadRatios(reader, field, value, address);
				}
				return Fail(reader, "champ de genre inconnu");
			}

			/// Le rang d'une section par son mot, selon qu'une couche est ouverte ou non ; kSectionCount si aucune.
			uint32 FindSection(const NkSlice &word, bool layerOpen) noexcept {
				for (uint32 i = 0u; i < kSectionCount; ++i) {
					const bool opensLayer = i == kLayerSection;
					const bool reachable = opensLayer ? !layerOpen : kSections[i].inLayer == layerOpen;
					if (reachable && Equal(word, kSections[i].keyword)) {
						return i;
					}
				}
				return kSectionCount;
			}

			/// Vrai si le mot existe ailleurs (dans une couche alors qu'on est dehors, ou l'inverse).
			bool KnownElsewhere(const NkSlice &word) noexcept {
				for (uint32 i = 0u; i < kSectionCount; ++i) {
					if (Equal(word, kSections[i].keyword)) {
						return true;
					}
				}
				return false;
			}

			/// Le paramètre déclaré sous ce nom, ou nul.
			const NkSfxParameter *FindParameter(const NkSfxRecipe &recipe, const char *name) noexcept {
				for (uint32 i = 0u; i < recipe.parameterCount; ++i) {
					if (SameName(recipe.parameters[i].name, name)) {
						return &recipe.parameters[i];
					}
				}
				return nullptr;
			}

			/// Ce qui ne se voit qu'une fois la ligne entière lue.
			bool CheckLine(NkReader &reader, uint32 section, const uint8 *base) noexcept {
				const NkSfxRecipe &recipe = *reader.recipe;
				const char *keyword = kSections[section].keyword;
				if (section == kRecipeSection && recipe.name[0] == '\0') {
					return Fail(reader, "recette sans nom");
				}
				if (section == kLayerSection) {
					const NkSfxLayer &layer = reader.Layer();
					if (layer.name[0] == '\0') {
						return Fail(reader, "couche sans nom");
					}
					for (uint32 i = 0u; i + 1u < recipe.layerCount; ++i) {
						if (SameName(recipe.layers[i].name, layer.name)) {
							return Fail(reader, "deux couches nommées « %s »", layer.name);
						}
					}
				} else if (SameName(keyword, "parametre")) {
					const NkSfxParameter &parameter = *reinterpret_cast<const NkSfxParameter *>(base);
					if (parameter.name[0] == '\0') {
						return Fail(reader, "paramètre sans nom");
					}
					if (FindParameter(recipe, parameter.name) != &parameter) {
						return Fail(reader, "deux paramètres nommés « %s »", parameter.name);
					}
					const bool ordered = parameter.minimum < parameter.maximum &&
										 parameter.defaultValue >= parameter.minimum &&
										 parameter.defaultValue <= parameter.maximum;
					if (!ordered) {
						return Fail(reader, "paramètre « %s » : il faut min < max, et defaut entre les deux",
									parameter.name);
					}
				} else if (SameName(keyword, "grains")) {
					const NkSfxGrains &grains = *reinterpret_cast<const NkSfxGrains *>(base);
					if (grains.minFrequency > grains.maxFrequency || grains.minDecay > grains.maxDecay) {
						return Fail(reader, "grains : un minimum dépasse son maximum");
					}
				} else if (SameName(keyword, "echantillon")) {
					if (reinterpret_cast<const NkSfxSample *>(base)->path[0] == '\0') {
						return Fail(reader, "echantillon sans fichier");
					}
				} else if (SameName(keyword, "courbe")) {
					const NkSfxCurve &curve = reinterpret_cast<const NkSfxLifeCurve *>(base)->curve;
					if (curve.count == 0u) {
						return Fail(reader, "courbe sans clés");
					}
					// Une boucle revient à son début : une courbe qui n'y revient pas ferait une marche à la couture.
					const float32 gap = curve.keys[curve.count - 1u].value - curve.keys[0].value;
					if (recipe.loop && gap != 0.f) {
						return Fail(reader, "courbe d'une boucle : la dernière clé doit valoir la première");
					}
				} else if (SameName(keyword, "pilote")) {
					const NkSfxDriver &driver = *reinterpret_cast<const NkSfxDriver *>(base);
					if (driver.curve.count == 0u) {
						return Fail(reader, "pilote sans clés");
					}
					if (FindParameter(recipe, driver.parameter) == nullptr) {
						return Fail(reader, "pilote : paramètre inconnu « %s »", driver.parameter);
					}
				}
				return true;
			}

			/// Retire le prochain mot de la ligne (séparés par des espaces ou des tabulations) ; vide à la fin.
			NkSlice TakeWord(NkSlice &rest) noexcept {
				while (rest.size > 0u && (rest.data[0] == ' ' || rest.data[0] == '\t')) {
					++rest.data;
					--rest.size;
				}
				NkSlice word;
				word.data = rest.data;
				while (word.size < rest.size && rest.data[word.size] != ' ' && rest.data[word.size] != '\t') {
					++word.size;
				}
				rest.data += word.size;
				rest.size -= word.size;
				return word;
			}

			/// Les paires clé=valeur d'une section.
			bool ReadPairs(NkReader &reader, const NkSection &section, NkSlice rest, uint8 *base) noexcept {
				uint32 seen = 0u;
				for (NkSlice pair = TakeWord(rest); pair.size > 0u; pair = TakeWord(rest)) {
					NkSlice value = pair;
					const NkSlice key = TakeUntil(value, '=');
					if (key.size == pair.size) {
						return Fail(reader, "attendu clé=valeur, lu « %.*s »", Quoted(pair), pair.data);
					}
					uint32 rank = 0u;
					while (rank < section.fieldCount && !Equal(key, section.fields[rank].key)) {
						++rank;
					}
					if (rank == section.fieldCount) {
						if (reader.lax) {
							continue;
						}
						return Fail(reader, "clé inconnue « %.*s » dans « %s »", Quoted(key), key.data,
									section.keyword);
					}
					if ((seen & (1u << rank)) != 0u) {
						return Fail(reader, "clé « %s » donnée deux fois", section.fields[rank].key);
					}
					seen |= 1u << rank;
					if (!ReadValue(reader, section.fields[rank], value, base)) {
						return false;
					}
				}
				return true;
			}

			/// Une ligne sans commentaire : une section, ou « fin ».
			bool ReadLine(NkReader &reader, NkSlice rest) noexcept {
				const NkSlice word = TakeWord(rest);
				if (word.size == 0u) {
					return true;
				}
				if (Equal(word, "fin")) {
					if (!reader.layerOpen) {
						return Fail(reader, "« fin » sans couche ouverte");
					}
					if (TakeWord(rest).size != 0u) {
						return Fail(reader, "« fin » ne prend rien après lui");
					}
					reader.layerOpen = false;
					return true;
				}

				const uint32 rank = FindSection(word, reader.layerOpen);
				if (rank == kSectionCount) {
					if (!KnownElsewhere(word)) {
						return Fail(reader, "section inconnue « %.*s »", Quoted(word), word.data);
					}
					return Fail(reader,
								reader.layerOpen ? "« %.*s » n'a pas sa place dans une couche (« fin » oublié ?)"
												 : "« %.*s » n'a sa place que dans une couche",
								Quoted(word), word.data);
				}
				if (rank != kRecipeSection && (reader.seenInRecipe & (1u << kRecipeSection)) == 0u) {
					return Fail(reader, "la ligne « recette » doit venir en premier");
				}

				const NkSection &section = kSections[rank];
				if (rank == kLayerSection) {
					if (reader.recipe->layerCount >= NK_SFX_LAYERS_MAX) {
						return Fail(reader, "plus de %u couches", NK_SFX_LAYERS_MAX);
					}
					++reader.recipe->layerCount;
					reader.layerOpen = true;
					reader.seenInLayer = 0u;
				}
				uint8 *owner = section.inLayer ? reinterpret_cast<uint8 *>(&reader.Layer())
											   : reinterpret_cast<uint8 *>(reader.recipe);
				uint8 *base = owner + section.offset;

				if (section.rule == NkSectionRule::NK_SectionRule_Repeated) {
					uint32 &count = *reinterpret_cast<uint32 *>(owner + section.control);
					if (count >= section.maximum) {
						return Fail(reader, "plus de %u lignes « %s »", section.maximum, section.keyword);
					}
					base += static_cast<usize>(count) * section.stride;
					++count;
				} else {
					uint32 &seen = section.inLayer ? reader.seenInLayer : reader.seenInRecipe;
					if ((seen & (1u << rank)) != 0u) {
						return Fail(reader, "« %s » donnée deux fois", section.keyword);
					}
					seen |= 1u << rank;
				}
				if (section.rule == NkSectionRule::NK_SectionRule_Optional) {
					*reinterpret_cast<bool *>(owner + section.control) = true;
				}
				if (section.rule == NkSectionRule::NK_SectionRule_Source &&
					static_cast<uint32>(reader.Layer().source) != section.control) {
					return Fail(reader, "« %s » dans une couche de type « %s »", section.keyword,
								kSources[static_cast<uint32>(reader.Layer().source)]);
				}
				return ReadPairs(reader, section, rest, base) && CheckLine(reader, rank, base);
			}

			/// Le texte entier : l'en-tête « nksfx 1 », puis les sections.
			bool ReadAll(NkReader &reader, NkSlice text) noexcept {
				bool headerRead = false;
				while (text.size > 0u) {
					NkSlice line = TakeUntil(text, '\n');
					++reader.line;
					line = TakeUntil(line, '#');
					if (line.size > 0u && line.data[line.size - 1u] == '\r') {
						--line.size;
					}
					for (uint32 i = 0u; i < line.size; ++i) {
						const uint8 c = static_cast<uint8>(line.data[i]);
						if (c < 32u && c != '\t') {
							return Fail(reader, "caractère de contrôle %u dans le texte", static_cast<uint32>(c));
						}
					}
					if (headerRead) {
						if (!ReadLine(reader, line)) {
							return false;
						}
						continue;
					}
					const NkSlice magic = TakeWord(line);
					if (magic.size == 0u) {
						continue;
					}
					uint32 version = 0u;
					if (!Equal(magic, "nksfx") || !ReadInteger(TakeWord(line), version)) {
						return Fail(reader, "ce n'est pas une recette (attendu « nksfx %u » en tête)",
									NK_SFX_FORMAT_VERSION);
					}
					if (version != NK_SFX_FORMAT_VERSION) {
						return Fail(reader, "version %u inconnue (ce lecteur lit la %u)", version,
									NK_SFX_FORMAT_VERSION);
					}
					headerRead = true;
				}
				if (!headerRead) {
					return Fail(reader, "texte vide (attendu « nksfx %u » en tête)", NK_SFX_FORMAT_VERSION);
				}
				if (reader.layerOpen) {
					return Fail(reader, "couche « %s » sans « fin »", reader.Layer().name);
				}
				if ((reader.seenInRecipe & (1u << kRecipeSection)) == 0u) {
					return Fail(reader, "aucune ligne « recette »");
				}
				if (reader.recipe->layerCount == 0u) {
					return Fail(reader, "recette sans couche");
				}
				return true;
			}

			// -----------------------------------------------------------------
			// L'écriture
			// -----------------------------------------------------------------

			/// Le décimal le plus court, de 6 à 9 chiffres, qui se relit au bit près.
			void AppendReal(NkString &output, float32 value) {
				char text[40];
				for (int32 digits = 6; digits <= 9; ++digits) {
					NkSnprintf(text, sizeof(text), "%.*g", digits, static_cast<float64>(value));
					NkSlice slice;
					slice.data = text;
					while (text[slice.size] != '\0') {
						++slice.size;
					}
					float32 reread = 0.f;
					if (ReadReal(slice, reread) && FloatToBits(reread) == FloatToBits(value)) {
						break;
					}
				}
				output.Append(text);
			}

			/// Une valeur, selon le genre de son champ.
			void AppendValue(NkString &output, const NkField &field, const uint8 *base) {
				const uint8 *address = base + field.offset;
				switch (field.kind) {
					case NkFieldKind::NK_FieldKind_Real:
						AppendReal(output, *reinterpret_cast<const float32 *>(address));
						break;
					case NkFieldKind::NK_FieldKind_Integer: {
						char text[16];
						NkSnprintf(text, sizeof(text), "%u", *reinterpret_cast<const uint32 *>(address));
						output.Append(text);
						break;
					}
					case NkFieldKind::NK_FieldKind_Boolean:
						output.Append(*reinterpret_cast<const bool *>(address) ? "oui" : "non");
						break;
					case NkFieldKind::NK_FieldKind_Name:
					case NkFieldKind::NK_FieldKind_Path: {
						const uint32 capacity =
							field.kind == NkFieldKind::NK_FieldKind_Name ? NK_SFX_NAME_MAX : NK_SFX_PATH_MAX;
						const char *text = reinterpret_cast<const char *>(address);
						for (uint32 i = 0u; i < capacity && text[i] != '\0'; ++i) {
							output.Append(text[i]);
						}
						break;
					}
					case NkFieldKind::NK_FieldKind_Choice:
						// Une valeur hors de l'énumération s'écrit « ? », que la relecture refuse.
						output.Append(*address < field.words.count ? field.words.words[*address] : "?");
						break;
					case NkFieldKind::NK_FieldKind_Keys: {
						const NkSfxCurve &curve = *reinterpret_cast<const NkSfxCurve *>(address);
						for (uint32 i = 0u; i < curve.count && i < NK_SFX_KEYS_MAX; ++i) {
							if (i > 0u) {
								output.Append(',');
							}
							AppendReal(output, curve.keys[i].position);
							output.Append(':');
							AppendReal(output, curve.keys[i].value);
						}
						break;
					}
					case NkFieldKind::NK_FieldKind_Ratios: {
						const NkSfxModes &modes =
							*reinterpret_cast<const NkSfxModes *>(address - __builtin_offsetof(NkSfxModes, ratioCount));
						if (modes.ratioCount == 0u) {
							output.Append("aucun");
						}
						for (uint32 i = 0u; i < modes.ratioCount && i < NK_SFX_RATIOS_MAX; ++i) {
							if (i > 0u) {
								output.Append(',');
							}
							AppendReal(output, modes.ratios[i]);
						}
						break;
					}
				}
			}

			/// Une section, autant de fois que sa règle le demande. Faux si un compte dépasse son tableau.
			bool AppendSection(NkString &output, const NkSection &section, const uint8 *owner) {
				uint32 count = 1u;
				if (section.rule == NkSectionRule::NK_SectionRule_Optional) {
					count = *reinterpret_cast<const bool *>(owner + section.control) ? 1u : 0u;
				} else if (section.rule == NkSectionRule::NK_SectionRule_Repeated) {
					count = *reinterpret_cast<const uint32 *>(owner + section.control);
				} else if (section.rule == NkSectionRule::NK_SectionRule_Source) {
					const NkSfxLayer &layer = *reinterpret_cast<const NkSfxLayer *>(owner);
					count = static_cast<uint32>(layer.source) == section.control ? 1u : 0u;
				}
				if (count > section.maximum) {
					return false;
				}
				for (uint32 i = 0u; i < count; ++i) {
					const uint8 *base = owner + section.offset + static_cast<usize>(i) * section.stride;
					output.Append(section.keyword);
					for (uint32 f = 0u; f < section.fieldCount; ++f) {
						output.Append(' ');
						output.Append(section.fields[f].key);
						output.Append('=');
						AppendValue(output, section.fields[f], base);
					}
					output.Append('\n');
				}
				return true;
			}

			/// Les couches, chacune de « couche » à « fin ».
			bool AppendLayers(NkString &output, const NkSfxRecipe &recipe) {
				for (uint32 l = 0u; l < recipe.layerCount; ++l) {
					const uint8 *owner = reinterpret_cast<const uint8 *>(&recipe.layers[l]);
					for (uint32 s = 0u; s < kSectionCount; ++s) {
						if (kSections[s].inLayer && !AppendSection(output, kSections[s], owner)) {
							return false;
						}
					}
					output.Append("fin\n");
				}
				return true;
			}

			/// La recette entière, sans vérifier ses valeurs. Faux si un compte dépasse son tableau.
			bool AppendRecipe(NkString &output, const NkSfxRecipe &recipe) {
				if (recipe.layerCount > NK_SFX_LAYERS_MAX) {
					return false;
				}
				char header[32];
				NkSnprintf(header, sizeof(header), "nksfx %u\n", NK_SFX_FORMAT_VERSION);
				output.Append(header);
				const uint8 *owner = reinterpret_cast<const uint8 *>(&recipe);
				for (uint32 s = 0u; s < kSectionCount; ++s) {
					// Les couches s'écrivent à la place de leur première section ; les autres sont déjà dedans.
					if (s == kLayerSection) {
						if (!AppendLayers(output, recipe)) {
							return false;
						}
					} else if (!kSections[s].inLayer && !AppendSection(output, kSections[s], owner)) {
						return false;
					}
				}
				return true;
			}

		} // namespace

		bool NkSfxReadText(const char *text, usize size, NkSfxRecipe &output, NkSfxFormatError *error) {
			output = NkSfxRecipe();
			if (error != nullptr) {
				*error = NkSfxFormatError();
			}
			NkReader reader;
			reader.recipe = &output;
			reader.error = error;
			reader.lax = NkSfxMutationRequested("sfx-format-laxiste");
			if (text == nullptr || size > 0x7FFFFFFFu) {
				return Fail(reader, "aucun texte, ou texte démesuré");
			}
			NkSlice slice;
			slice.data = text;
			slice.size = static_cast<uint32>(size);
			if (!ReadAll(reader, slice)) {
				output = NkSfxRecipe();
				return false;
			}
			return true;
		}

		bool NkSfxWriteText(const NkSfxRecipe &recipe, NkString &output, NkSfxFormatError *error) {
			output.Clear();
			if (error != nullptr) {
				*error = NkSfxFormatError();
			}
			if (!AppendRecipe(output, recipe)) {
				NkReader reader;
				reader.error = error;
				output.Clear();
				return Fail(reader, "un compte dépasse son tableau (couches, filtres, courbes, paramètres)");
			}
			// La relecture stricte EST la validation : une seule règle, et ce qui est écrit se relit toujours.
			NkSfxRecipe reread;
			if (!NkSfxReadText(output.CStr(), output.Size(), reread, error)) {
				output.Clear();
				return false;
			}
			// Un « # » dans un nom couperait la ligne sans la rendre fausse : les deux textes doivent être les mêmes.
			NkString again;
			if (!AppendRecipe(again, reread) || again.Size() != output.Size() ||
				!SameName(again.CStr(), output.CStr())) {
				NkReader reader;
				reader.error = error;
				output.Clear();
				return Fail(reader, "un nom ou un chemin contient un caractère interdit");
			}
			return true;
		}

		bool NkSfxValidate(const NkSfxRecipe &recipe, NkSfxFormatError *error) {
			NkString text;
			return NkSfxWriteText(recipe, text, error);
		}

	} // namespace sfx
} // namespace nkentseu
