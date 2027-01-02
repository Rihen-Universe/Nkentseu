/**
 * @file NkSfxRecipe.h
 * @brief La recette d'un son : ses couches, ses paramètres pilotés par le jeu et ses effets.
 * @details Des structures simples, sans pointeur ni allocation : une recette se copie, se compare par son texte et se
 *          range où l'hôte veut. Le texte .nksfx (NkSfxFormat.h) la décrit entièrement ; NkSfxRender.h la joue.
 *
 *          Tout ce qui bouge s'ajoute dans des unités où l'addition a un sens : la hauteur en demi-tons, le volume en
 *          décibels, le filtre et le débit en octaves. Une courbe, une ondulation, un paramètre du jeu et le hasard
 *          peuvent donc viser la même chose sans se gêner.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKSFXCORE_NKSFXRECIPE_H__
#define __NKENTSEU_NKSFXCORE_NKSFXRECIPE_H__

#include "NKCore/NkTypes.h"
#include "NKSFXCore/NkSfxCurve.h"

namespace nkentseu {
	namespace sfx {

		// ---------------------------------------------------------------------
		// Les bornes d'une recette
		// ---------------------------------------------------------------------

		constexpr uint32 NK_SFX_NAME_MAX = 32u;		 ///< @brief La taille d'un nom, zéro final compris.
		constexpr uint32 NK_SFX_PATH_MAX = 128u;	 ///< @brief La taille d'un chemin, zéro final compris.
		constexpr uint32 NK_SFX_LAYERS_MAX = 12u;	 ///< @brief Le plus de couches d'une recette.
		constexpr uint32 NK_SFX_PARAMETERS_MAX = 8u; ///< @brief Le plus de paramètres pilotés par le jeu.
		constexpr uint32 NK_SFX_FILTERS_MAX = 3u;	 ///< @brief Le plus de filtres d'une couche.
		constexpr uint32 NK_SFX_CURVES_MAX = 4u;	 ///< @brief Le plus de courbes d'une couche.
		constexpr uint32 NK_SFX_WAVES_MAX = 4u;		 ///< @brief Le plus d'ondulations d'une couche.
		constexpr uint32 NK_SFX_DRIVERS_MAX = 8u;	 ///< @brief Le plus de liens d'une couche avec le jeu.
		constexpr uint32 NK_SFX_RATIOS_MAX = 16u;	 ///< @brief Le plus de rapports donnés à la main à des modes.
		constexpr uint32 NK_SFX_MODES_MAX = 64u;	 ///< @brief Le plus de modes d'une couche.

		// ---------------------------------------------------------------------
		// Les choix
		// ---------------------------------------------------------------------

		/// @brief D'où vient le son d'une couche.
		enum class NkSfxSource : uint8 {
			NK_SfxSource_Tone = 0,	///< un oscillateur (« ton »)
			NK_SfxSource_Noise = 1, ///< un souffle continu (« bruit »)
			NK_SfxSource_Grains =
				2, ///< une pluie de petits chocs : gouttes, graviers, explosions d'un moteur (« grains »)
			NK_SfxSource_Modes = 3, ///< un objet frappé qui résonne : tôle, cloche, bouton (« modes »)
			NK_SfxSource_Sample = 4 ///< un enregistrement (« echantillon »)
		};

		/// @brief La forme d'un oscillateur.
		enum class NkSfxWave : uint8 {
			NK_SfxWave_Sine = 0,	 ///< pur (« sinus »)
			NK_SfxWave_Triangle = 1, ///< doux (« triangle »)
			NK_SfxWave_Saw = 2,		 ///< riche (« scie »), adouci aux sauts contre le repliement
			NK_SfxWave_Pulse = 3	 ///< creux (« impulsion »), adouci aux sauts contre le repliement
		};

		/// @brief La couleur d'un bruit.
		enum class NkSfxNoiseColor : uint8 {
			NK_SfxNoiseColor_White = 0, ///< autant d'énergie partout (« blanc »)
			NK_SfxNoiseColor_Pink = 1,	///< -3 dB par octave, le plus naturel (« rose »)
			NK_SfxNoiseColor_Brown = 2	///< -6 dB par octave, grondant (« brun »)
		};

		/// @brief Ce qu'une courbe, une ondulation ou un paramètre du jeu fait bouger.
		enum class NkSfxTarget : uint8 {
			NK_SfxTarget_Pitch = 0,	 ///< en demi-tons (« hauteur »)
			NK_SfxTarget_Volume = 1, ///< en décibels (« volume »)
			NK_SfxTarget_Filter = 2, ///< en octaves, sur le PREMIER filtre de la couche (« filtre »)
			NK_SfxTarget_Rate = 3	 ///< en octaves, sur le débit des grains (« debit »)
		};

		/// @brief Le nombre de cibles.
		constexpr uint32 NK_SFX_TARGET_COUNT = 4u;

		/// @brief Le mouvement d'une ondulation.
		enum class NkSfxWobble : uint8 {
			NK_SfxWobble_Sine = 0,	///< régulier (« sinus »)
			NK_SfxWobble_Random = 1 ///< au hasard, sans à-coup : des rafales (« hasard »)
		};

		/// @brief Le genre d'un filtre (ceux de NkBiquadFilter).
		enum class NkSfxFilterKind : uint8 {
			NK_SfxFilterKind_Low_Pass = 0,	///< garde le grave (« passe-bas »)
			NK_SfxFilterKind_High_Pass = 1, ///< garde l'aigu (« passe-haut »)
			NK_SfxFilterKind_Band_Pass = 2, ///< garde une bande (« passe-bande »)
			NK_SfxFilterKind_Notch = 3,		///< creuse une bande (« coupe-bande »)
			NK_SfxFilterKind_Peak = 4,		///< monte ou baisse une bande (« cloche »)
			NK_SfxFilterKind_Low_Shelf = 5, ///< monte ou baisse le grave (« etagere-basse »)
			NK_SfxFilterKind_High_Shelf = 6 ///< monte ou baisse l'aigu (« etagere-haute »)
		};

		/// @brief La courbe d'une saturation (celles de NkDistortionEffect).
		enum class NkSfxDrive : uint8 {
			NK_SfxDrive_Soft = 0, ///< « douce »
			NK_SfxDrive_Hard = 1, ///< « dure »
			NK_SfxDrive_Fuzz = 2, ///< « rugueuse »
			NK_SfxDrive_Warm = 3  ///< « chaude »
		};

		// ---------------------------------------------------------------------
		// Les sources d'une couche
		// ---------------------------------------------------------------------

		/// @brief Un oscillateur, avec une modulation de fréquence facultative.
		struct NkSfxTone {
				NkSfxWave wave = NkSfxWave::NK_SfxWave_Sine; ///< la forme
				float32 frequency = 440.f;					 ///< en hertz
				float32 pulseWidth = 0.5f;					 ///< la part haute d'une impulsion, ]0, 1[
				float32 phase = 0.f;						 ///< le départ, en tours [0, 1]
				float32 fmRatio = 2.f;						 ///< la fréquence du modulant, en multiples de la porteuse
				float32 fmIndex = 0.f;						 ///< la force de la modulation, en radians (0 : aucune)
		};

		/// @brief Un souffle continu.
		struct NkSfxNoise {
				NkSfxNoiseColor color = NkSfxNoiseColor::NK_SfxNoiseColor_White; ///< la couleur
		};

		/// @brief Une suite de petits sons amortis, réguliers ou au hasard.
		struct NkSfxGrains {
				float32 rate = 20.f;		  ///< les grains par seconde
				float32 regularity = 0.f;	  ///< [0, 1] 0 : au hasard, comme la pluie ; 1 : métronome, comme un moteur
				float32 minFrequency = 400.f; ///< la plus basse, en hertz
				float32 maxFrequency = 800.f; ///< la plus haute, en hertz
				float32 minDecay = 0.005f;	  ///< l'amortissement le plus court, en secondes (constante de temps)
				float32 maxDecay = 0.01f;	  ///< l'amortissement le plus long, en secondes
				float32 attack = 0.0003f;	  ///< la montée de chaque grain, en secondes
				float32 noise = 0.f;		  ///< [0, 1] la part de souffle dans chaque grain
				float32 sweep = 0.f;		  ///< en demi-tons, ce que la hauteur gagne pendant l'amortissement
				float32 levelSpread = 0.f;	  ///< en décibels, l'écart entre les grains forts et les faibles
				uint32 cycle = 1u;			  ///< les grains d'un tour (les cylindres d'un moteur)
				float32 cycleSpread = 0.f;	  ///< [0, 1] l'inégalité fixe entre les grains d'un tour
		};

		/// @brief Les résonances d'un objet frappé une fois.
		struct NkSfxModes {
				float32 frequency = 300.f;		   ///< le mode le plus grave, en hertz
				uint32 count = 8u;				   ///< le nombre de modes, [1, NK_SFX_MODES_MAX]
				float32 span = 3.f;				   ///< en octaves, l'étendue des modes tirés (sans rapports donnés)
				float32 slope = -3.f;			   ///< en décibels par octave, le niveau des modes aigus
				float32 decay = 0.3f;			   ///< l'amortissement du mode grave, en secondes
				float32 decaySlope = 0.5f;		   ///< [0, 3] plus il est grand, plus l'aigu s'éteint vite
				float32 detune = 0.f;			   ///< en demi-tons, l'écart tiré au hasard à chaque rendu
				float32 attack = 0.0005f;		   ///< la montée, en secondes
				uint32 ratioCount = 0u;			   ///< les rapports donnés ; 0 : les modes sont tirés
				float32 ratios[NK_SFX_RATIOS_MAX]; ///< la fréquence de chaque mode, en multiples du plus grave
		};

		/// @brief Un enregistrement lu par NKAudio.
		struct NkSfxSample {
				char path[NK_SFX_PATH_MAX] = {}; ///< le fichier, relatif au dossier de la recette
				float32 speed = 1.f;			 ///< la vitesse de lecture
		};

		// ---------------------------------------------------------------------
		// Ce qui façonne une couche
		// ---------------------------------------------------------------------

		/// @brief La montée, la chute, le soutien et la relâche (NkAdsrEnvelope de NKAudio).
		/// @note Sans effet dans une boucle, qui n'a ni début ni fin.
		struct NkSfxEnvelope {
				float32 attack = 0.002f;  ///< en secondes
				float32 decay = 0.f;	  ///< en secondes
				float32 sustain = 1.f;	  ///< [0, 1]
				float32 release = 0.005f; ///< en secondes
		};

		/// @brief Une courbe sur la vie de la couche.
		struct NkSfxLifeCurve {
				NkSfxTarget target = NkSfxTarget::NK_SfxTarget_Volume; ///< ce qui bouge
				NkSfxCurve curve;									   ///< position : l'instant relatif, [0, 1]
		};

		/// @brief Un va-et-vient, régulier ou au hasard.
		struct NkSfxOscillation {
				NkSfxTarget target = NkSfxTarget::NK_SfxTarget_Volume; ///< ce qui bouge
				NkSfxWobble shape = NkSfxWobble::NK_SfxWobble_Sine;	   ///< le mouvement
				float32 frequency = 1.f; ///< en hertz ; en boucle, arrondie à des tours entiers
				float32 depth = 1.f;	 ///< l'amplitude, dans l'unité de la cible
		};

		/// @brief Un lien avec le jeu : la valeur d'un paramètre règle la couche.
		struct NkSfxDriver {
				char parameter[NK_SFX_NAME_MAX] = {};				   ///< le nom d'un paramètre déclaré par la recette
				NkSfxTarget target = NkSfxTarget::NK_SfxTarget_Volume; ///< ce qui bouge
				NkSfxCurve curve;									   ///< position : la valeur du paramètre
		};

		/// @brief Un filtre de la couche.
		struct NkSfxFilter {
				NkSfxFilterKind kind = NkSfxFilterKind::NK_SfxFilterKind_Low_Pass; ///< le genre
				float32 frequency = 1000.f;										   ///< en hertz
				float32 q = 0.707f;												   ///< la finesse
				float32 gain = 0.f;												   ///< en décibels (cloche et étagères)
		};

		/// @brief Une saturation.
		struct NkSfxDistortion {
				bool present = false;							///< active (une ligne dans le texte)
				NkSfxDrive kind = NkSfxDrive::NK_SfxDrive_Soft; ///< la courbe
				float32 drive = 2.f;							///< le gain avant la saturation
				float32 output = 0.5f;							///< le niveau après la saturation
		};

		/// @brief Le hasard borné d'une couche : chaque rendu tire un écart dans [-borne, +borne].
		struct NkSfxJitter {
				float32 pitch = 0.f;  ///< en demi-tons
				float32 volume = 0.f; ///< en décibels
				float32 filter = 0.f; ///< en octaves
				float32 rate = 0.f;	  ///< en octaves
				float32 start = 0.f;  ///< en secondes, toujours un retard, [0, borne]
		};

		/// @brief Une couche : une source, et tout ce qui la façonne.
		struct NkSfxLayer {
				char name[NK_SFX_NAME_MAX] = {};					 ///< le nom, unique dans la recette
				NkSfxSource source = NkSfxSource::NK_SfxSource_Tone; ///< la source
				float32 start = 0.f;								 ///< le départ, en secondes (sans effet en boucle)
				float32 duration = 0.5f;							 ///< la durée, en secondes (sans effet en boucle)
				float32 volume = -6.f;								 ///< en décibels
				float32 pan = 0.f;									 ///< [-1, 1] de la gauche à la droite
				float32 width = 0.f; ///< [0, 1] l'étalement stéréo des bruits, grains et modes
				uint32 seed = 1u;	 ///< la graine propre de la couche

				NkSfxTone tone;		///< lu si source vaut Tone
				NkSfxNoise noise;	///< lu si source vaut Noise
				NkSfxGrains grains; ///< lu si source vaut Grains
				NkSfxModes modes;	///< lu si source vaut Modes
				NkSfxSample sample; ///< lu si source vaut Sample

				NkSfxEnvelope envelope;							 ///< le contour
				NkSfxJitter jitter;								 ///< le hasard borné
				NkSfxDistortion distortion;						 ///< la saturation, avant les filtres
				uint32 filterCount = 0u;						 ///< les filtres utilisés
				NkSfxFilter filters[NK_SFX_FILTERS_MAX];		 ///< les filtres, dans l'ordre
				uint32 curveCount = 0u;							 ///< les courbes utilisées
				NkSfxLifeCurve curves[NK_SFX_CURVES_MAX];		 ///< les courbes
				uint32 oscillationCount = 0u;					 ///< les ondulations utilisées
				NkSfxOscillation oscillations[NK_SFX_WAVES_MAX]; ///< les ondulations
				uint32 driverCount = 0u;						 ///< les liens utilisés
				NkSfxDriver drivers[NK_SFX_DRIVERS_MAX];		 ///< les liens avec le jeu
		};

		// ---------------------------------------------------------------------
		// Les effets de la recette entière (ceux de NKAudio)
		// ---------------------------------------------------------------------

		/// @brief Un égaliseur à trois bandes (NkEq3BandEffect).
		struct NkSfxEqualizer {
				bool present = false;			///< actif
				float32 lowGain = 0.f;			///< en décibels
				float32 midGain = 0.f;			///< en décibels
				float32 highGain = 0.f;			///< en décibels
				float32 lowFrequency = 120.f;	///< en hertz
				float32 midFrequency = 1000.f;	///< en hertz
				float32 highFrequency = 8000.f; ///< en hertz
				float32 midQ = 1.f;				///< la finesse de la bande du milieu
		};

		/// @brief Un choeur (NkChorusEffect).
		struct NkSfxChorus {
				bool present = false;	 ///< actif
				float32 rate = 0.8f;	 ///< en hertz ; en boucle, arrondi à des tours entiers
				float32 depth = 0.003f;	 ///< en secondes
				float32 feedback = 0.1f; ///< [0, 0.9]
				float32 mix = 0.3f;		 ///< [0, 1]
		};

		/// @brief Un écho (NkDelayEffect).
		struct NkSfxEcho {
				bool present = false;	 ///< actif
				float32 time = 0.2f;	 ///< en secondes
				float32 feedback = 0.3f; ///< [0, 0.9]
				float32 mix = 0.25f;	 ///< [0, 1]
		};

		/// @brief Une réverbération (NkReverbEffect).
		struct NkSfxReverb {
				bool present = false;	  ///< active
				float32 room = 0.6f;	  ///< [0, 0.97] la taille
				float32 damping = 0.5f;	  ///< [0, 1] l'étouffement des aigus
				float32 preDelay = 0.01f; ///< en secondes
				float32 level = 0.2f;	  ///< [0, 2] ce qu'on ajoute au son direct, qui reste entier
		};

		/// @brief Un compresseur (NkCompressorEffect).
		struct NkSfxCompressor {
				bool present = false;	   ///< actif
				float32 threshold = -18.f; ///< en dBFS
				float32 ratio = 3.f;	   ///< le rapport
				float32 attack = 5.f;	   ///< en millisecondes
				float32 release = 80.f;	   ///< en millisecondes
				float32 makeup = 0.f;	   ///< en décibels
		};

		// ---------------------------------------------------------------------
		// La recette
		// ---------------------------------------------------------------------

		/// @brief Un paramètre que le jeu règle : une vitesse, une force, une matière.
		struct NkSfxParameter {
				char name[NK_SFX_NAME_MAX] = {}; ///< le nom, unique dans la recette
				float32 minimum = 0.f;			 ///< la plus petite valeur
				float32 maximum = 1.f;			 ///< la plus grande valeur
				float32 defaultValue = 0.5f;	 ///< la valeur sans réglage du jeu
		};

		/// @brief Le hasard borné commun à toutes les couches, pour que le son varie d'un bloc.
		struct NkSfxVariation {
				float32 pitch = 0.f;  ///< en demi-tons
				float32 volume = 0.f; ///< en décibels
		};

		/// @brief La recette d'un son.
		struct NkSfxRecipe {
				char name[NK_SFX_NAME_MAX] = {}; ///< le nom
				uint32 seed = 1u;				 ///< la graine de la recette (la forme des objets : modes, cylindres)
				float32 duration = 1.f;			 ///< en secondes
				bool loop = false;				 ///< le son se répète sans couture
				uint32 channels = 1u;			 ///< 1 (pour un son placé dans la scène) ou 2
				uint32 sampleRate = 48000u;		 ///< en hertz
				float32 gain = 0.f;				 ///< en décibels, sur le mélange
				float32 ceiling = -1.f;			 ///< en dBFS, [-24, -1] : la crête ne le dépasse jamais

				NkSfxVariation variation;						  ///< le hasard commun
				uint32 parameterCount = 0u;						  ///< les paramètres utilisés
				NkSfxParameter parameters[NK_SFX_PARAMETERS_MAX]; ///< les paramètres
				uint32 layerCount = 0u;							  ///< les couches utilisées
				NkSfxLayer layers[NK_SFX_LAYERS_MAX];			  ///< les couches, dans l'ordre du texte

				NkSfxDistortion distortion; ///< le premier effet du mélange
				NkSfxEqualizer equalizer;	///< le deuxième
				NkSfxChorus chorus;			///< le troisième
				NkSfxEcho echo;				///< le quatrième
				NkSfxCompressor compressor; ///< le cinquième
				NkSfxReverb reverb;			///< le dernier
		};

	} // namespace sfx
} // namespace nkentseu

#endif // __NKENTSEU_NKSFXCORE_NKSFXRECIPE_H__
