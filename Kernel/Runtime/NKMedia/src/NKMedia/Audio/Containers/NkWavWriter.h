// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkWavWriter.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Écriture d'un fichier WAV (RIFF/WAVE) à partir d'échantillons PCM déjà entrelacés.
 * @ingroup MediaModule
 * @note Le muxer écrit les octets reçus tels quels, sans conversion et sans dépendre de NKAudio (même principe que
 *       NkAviWriter). L'en-tête canonique fait 44 octets (RIFF, fmt, data) ; ses tailles sont réécrites à la
 *       fermeture. Référence : spécification RIFF/WAVE (Microsoft, IBM).
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKWAVWRITER_H__
#define __NKENTSEU_NKMEDIA_NKWAVWRITER_H__

#include "NKCore/NkTypes.h"
#include "NKFileSystem/NkFile.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkWavWriter
		 * @brief Écrit un fichier .wav : en-tête RIFF/WAVE, puis les échantillons reçus, puis les tailles à la
		 * fermeture.
		 * @ingroup MediaModule
		 * @note Un seul fil à la fois : l'objet n'est pas protégé contre des appels concurrents.
		 */
		struct NkWavWriter {
			public:
				/**
				 * @fn Open
				 * @brief Ouvre (ou crée) le fichier et écrit l'en-tête RIFF/WAVE (fmt, puis le début de data).
				 * @param path Chemin du fichier à écrire ; un fichier existant est vidé puis réécrit.
				 * @param sampleRate Fréquence d'échantillonnage, en hertz (strictement positive).
				 * @param channels Nombre de canaux entrelacés (strictement positif).
				 * @param bitsPerSample Bits par échantillon : 8, 16, 24 ou 32 en PCM entier ; 32 ou 64 si isFloat.
				 * @param isFloat Vrai pour des flottants IEEE (WAVE_FORMAT_IEEE_FLOAT), faux pour du PCM entier.
				 * @return Faux si un paramètre est invalide (valeur nulle ou négative, bits non multiples de 8) ou si
				 * le fichier ne s'ouvre pas ; vrai sinon.
				 */
				bool Open(const char *path, int32 sampleRate, int32 channels, int32 bitsPerSample,
						  bool isFloat = false);

				/**
				 * @fn WriteSamples
				 * @brief Ajoute des échantillons entrelacés bruts à la fin du bloc data, sans conversion.
				 * @param data Les octets à écrire, déjà au format annoncé à Open ; l'appelant garde la mémoire.
				 * @param size Nombre d'octets à écrire.
				 * @return Faux si le fichier n'est pas ouvert, si data est nul ou si size vaut 0 ; vrai sinon.
				 * @note Peut s'appeler plusieurs fois (écriture en flux) : le bloc data grandit à chaque appel.
				 */
				bool WriteSamples(const void *data, usize size);

				/**
				 * @fn Close
				 * @brief Réécrit les tailles RIFF et data dans l'en-tête, puis ferme le fichier.
				 * @return Faux si le fichier n'était pas ouvert ; vrai sinon.
				 */
				bool Close();

				/**
				 * @fn IsOpen
				 * @brief Dit si un fichier est ouvert en écriture.
				 * @return Vrai entre un Open réussi et Close.
				 */
				bool IsOpen() const {
					return mFile.IsOpen();
				}

				/**
				 * @fn BytesWritten
				 * @brief Donne le nombre d'octets d'échantillons écrits jusqu'ici (taille du bloc data).
				 * @return La somme des tailles passées à WriteSamples depuis Open, en octets.
				 */
				usize BytesWritten() const {
					return mDataSize;
				}

				/**
				 * @fn SelfTest
				 * @brief Banc du module : écrit un petit WAV PCM 16 bits dans un fichier temporaire, le relit en RIFF
				 * brut et vérifie l'en-tête et les échantillons, à l'octet près.
				 * @return Vrai si tout est conforme.
				 */
				static bool SelfTest();

			private:
				NkFile mFile;
				usize mDataSize = 0;

				// Positions à rapiécer.
				nk_int64 mRiffSizePos = 0;
				nk_int64 mDataSizePos = 0;

				void PutU32(uint32 v);
				void PutU16(uint16 v);
				void PutBytes(const void *p, usize n);
				void PatchU32(nk_int64 pos, uint32 v);
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKWAVWRITER_H__
