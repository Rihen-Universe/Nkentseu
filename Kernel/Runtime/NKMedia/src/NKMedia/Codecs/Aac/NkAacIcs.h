/**
 * @file NkAacIcs.h
 * @brief Le flux d'un canal AAC-LC (individual_channel_stream, ISO/IEC 14496-3, §4.4.2) : gain global, ics_info,
 *        sections, facteurs d'échelle, impulsions, TNS et coefficients quantifiés.
 * @ingroup MediaModule
 * @note Un objet est l'état décodé d'un canal pour une trame ; impulsions et TNS sont lus ici et appliqués plus
 *       tard (NkAacDequant, NkAacTns).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKAACICS_H__
#define __NKENTSEU_NKMEDIA_NKAACICS_H__

#include "NKCore/NkTypes.h"
#include "NKMedia/Codecs/Aac/NkAacBitReader.h"

namespace nkentseu {
	namespace media {

		// Données TNS brutes (coefficients non décodés ; application en brique TNS).
		/**
		 * @struct NkAacTnsData
		 * @brief Les données TNS brutes d'un canal (coefficients non décodés), appliquées par NkAacTns.
		 * @ingroup MediaModule
		 */
		struct NkAacTnsData {
				uint8 nFilt[8]; ///< Nombre de filtres TNS par fenêtre.
				uint8 coefRes[8]; ///< Résolution des coefficients par fenêtre.
				uint8 length[8][4]; ///< Longueur de chaque filtre, en bandes, par fenêtre.
				uint8 order[8][4]; ///< Ordre de chaque filtre.
				uint8 direction[8][4]; ///< Sens de filtrage (0 : montant, 1 : descendant).
				uint8 coefCompress[8][4]; ///< Drapeau de compression des coefficients.
				uint8 coef[8][4][32]; ///< Indices des coefficients transmis.
		};

		// Données de pulses (ajout d'amplitude sur quelques coefficients ; appliqué en dequant).
		/**
		 * @struct NkAacPulseData
		 * @brief Les impulsions d'un canal (amplitude ajoutée à quelques coefficients), appliquées par NkAacDequant.
		 * @ingroup MediaModule
		 */
		struct NkAacPulseData {
				uint8 numberPulse; ///< + 1 = nombre réel
				uint8 pulseStartSfb; ///< Première bande d'échelle concernée par les impulsions.
				uint8 pulseOffset[4]; ///< Décalage de chaque impulsion par rapport à la précédente.
				uint8 pulseAmp[4]; ///< Amplitude de chaque impulsion.
		};

		/**
		 * @struct NkAacIcs
		 * @brief L'état décodé d'un canal AAC pour une trame : fenêtres, sections, facteurs d'échelle et coefficients
		 *        quantifiés.
		 * @ingroup MediaModule
		 */
		struct NkAacIcs {
			public:
				static constexpr int32 kMaxSfb = 51; ///< Nombre maximal de bandes d'échelle par fenêtre.
				static constexpr int32 kMaxWindows = 8; ///< Nombre maximal de fenêtres (blocs courts).
				static constexpr int32 kFrameLen = 1024; ///< Longueur d'une trame en échantillons.

				// --- ics_info ---
				int32 windowSequence = 0; ///< 0=ONLY_LONG 1=LONG_START 2=EIGHT_SHORT 3=LONG_STOP
				int32 windowShape = 0;	  ///< 0=sine 1=KBD
				int32 maxSfb = 0; ///< Indice de la dernière bande transmise, plus une.
				int32 scaleFactorGrouping = 0; ///< Groupement des fenêtres courtes, tel que lu dans le flux.
				int32 numWindows = 1; ///< Nombre de fenêtres (1 ou 8).
				int32 numWindowGroups = 1; ///< Nombre de groupes de fenêtres.
				int32 windowGroupLength[kMaxWindows] = {1}; ///< Nombre de fenêtres de chaque groupe.
				int32 numSwb = 0; ///< Nombre de bandes d'échelle de la séquence de fenêtres.
				uint16 swbOffset[64] = {0};			 ///< offsets de bande (0..numSwb) → coefficients
				uint16 sectSfbOffset[8][64] = {{0}}; ///< offset coefficient par groupe/bande

				/// @brief --- niveau élément ---
				int32 globalGain = 0;
				bool pulseDataPresent = false; ///< Vrai si des impulsions sont présentes.
				bool tnsDataPresent = false; ///< Vrai si le filtrage TNS est présent.
				bool gainControlPresent = false; ///< Vrai si le contrôle de gain est présent.
				NkAacPulseData pulse = {}; ///< Les impulsions lues.
				NkAacTnsData tns = {}; ///< Les données TNS lues.

				/// @brief --- section_data ---
				int32 numSec[kMaxWindows] = {0};
				uint8 sectCb[8][kMaxSfb] = {{0}}; ///< Livre de codes de chaque section, par groupe.
				uint8 sectStart[8][kMaxSfb] = {{0}}; ///< Première bande de chaque section, par groupe.
				uint8 sectEnd[8][kMaxSfb] = {{0}}; ///< Bande suivant la fin de chaque section, par groupe.
				uint8 sfbCb[8][kMaxSfb] = {{0}}; ///< codebook par sfb (développé depuis les sections)

				/// @brief --- scale_factor_data ---
				int16 scaleFactors[8][kMaxSfb] = {{0}};

				/// @brief --- spectral_data : coefficients quantifiés signés (layout groupé) ---
				int32 specQuant[kFrameLen] = {0};

				// Parse le flux d'UN canal (individual_channel_stream). `sfIndex` =
				// sampling_frequency_index (0..11). Si `shared` != nullptr (canal d'un CPE à
				// fenêtre commune), l'ics_info n'est PAS relu : les champs de fenêtre/regroupement
				// sont copiés depuis `shared`. Renvoie false si invalide / non-LC.
				/**
				 * @fn ParseChannel
				 * @brief Lit le flux d'un canal.
				 * @param br Le lecteur.
				 * @param sfIndex Le sampling_frequency_index (0 à 11).
				 * @param shared Pour un CPE à fenêtre commune, le canal dont copier les champs de fenêtre et de
				 *        regroupement (l'ics_info n'est alors pas relu) ; nullptr sinon.
				 * @return false si le bit réservé vaut 1, si max_sfb dépasse le nombre de bandes, si la prédiction ou
				 *         le contrôle de gain (hors AAC-LC) sont présents, si une section est invalide (livre 12,
				 *         débordement) ou si un facteur d'échelle sort de 0..255.
				 */
				bool ParseChannel(NkAacBitReader &br, int32 sfIndex, const NkAacIcs *shared = nullptr);

				// Parse UNIQUEMENT l'ics_info (fenêtre + regroupement) : pour l'en-tête partagé
				// d'un channel_pair_element à fenêtre commune.
				/**
				 * @fn ParseIcsInfoPublic
				 * @brief Lit seulement l'ics_info (fenêtre et regroupement), pour l'en-tête partagé d'un CPE à fenêtre
				 *        commune.
				 * @param br Le lecteur.
				 * @param sfIndex Le sampling_frequency_index (0 à 11).
				 * @return false si le bit réservé vaut 1, si max_sfb dépasse le nombre de bandes ou si la prédiction
				 *         est présente.
				 */
				bool ParseIcsInfoPublic(NkAacBitReader &br, int32 sfIndex);

				/**
				 * @fn SelfTest
				 * @brief Forge un canal long valide (44 100 Hz, 4 bandes, livre 1, 4 mots connus), le lit et vérifie
				 *        chaque champ.
				 * @return true si tout concorde.
				 */
				static bool SelfTest();

			private:
				bool ParseIcsInfo(NkAacBitReader &br, int32 sfIndex);
				void CopyIcsInfo(const NkAacIcs &src);
				void ComputeGrouping(int32 sfIndex);
				bool ParseSectionData(NkAacBitReader &br);
				bool ParseScaleFactorData(NkAacBitReader &br);
				void ParsePulseData(NkAacBitReader &br);
				void ParseTnsData(NkAacBitReader &br);
				void ParseSpectralData(NkAacBitReader &br);
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKAACICS_H__
