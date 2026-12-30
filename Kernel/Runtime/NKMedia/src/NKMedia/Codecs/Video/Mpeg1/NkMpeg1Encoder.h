// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkMpeg1Encoder.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Encodeur MPEG-1 Video (ISO/IEC 11172-2) écrit de zéro, sans ffmpeg : flux élémentaire .m1v.
 * @ingroup MediaModule
 * @note Un vrai codec compressé par DCT, lisible par ffmpeg, VLC et les lecteurs courants. Chaîne : RGB, YCbCr 4:2:0,
 *       DCT 8x8, quantification, zig-zag, VLC (course, niveau), flux de bits. Images I, puis images P (compensation
 *       de mouvement) entre deux I selon le gop ; l'ancien en-tête annonçait les P « à venir ». Seules les tables du
 *       format sont reprises ; les algorithmes sont réécrits.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKMPEG1ENCODER_H__
#define __NKENTSEU_NKMEDIA_NKMPEG1ENCODER_H__

#include "NKCore/NkTypes.h"
#include "NKMedia/Video/NkBitWriter.h"
#include "NKMedia/Video/NkVideoTypes.h" // NkVideoInputFormat
#include "NKFileSystem/NkFile.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkMpeg1Encoder
		 * @brief L'encodeur MPEG-1 Video : Open, WriteFrame pour chaque image, puis Close.
		 * @ingroup MediaModule
		 */
		struct NkMpeg1Encoder {
			public:
				/**
				 * @fn Open
				 * @brief Ouvre le fichier de sortie et alloue les plans de travail.
				 * @param path Chemin du flux élémentaire (.m1v, .mpg) ; un fichier existant est remplacé.
				 * @param width Largeur des images, en pixels (complétée en interne au multiple de 16).
				 * @param height Hauteur des images, en pixels (complétée au multiple de 16).
				 * @param fpsNum Numérateur des images par seconde.
				 * @param fpsDen Dénominateur des images par seconde.
				 * @param qscale Échelle de quantification, ramenée entre 1 et 31 (petit : meilleure qualité).
				 * @param gop Intervalle entre images I, les autres étant des P ; 1 (ou moins) : que des I.
				 * @return Faux si une dimension ou fpsNum ou fpsDen n'est pas strictement positif, si la mémoire
				 * manque, ou si le fichier ne s'ouvre pas ; vrai sinon.
				 * @note Vérifié au 24/12/2026 : si le fichier ne s'ouvre pas après les allocations, les plans ne sont
				 *       pas libérés, et un second Open sans Close n'est pas refusé (fuite). Constat non corrigé, relevé
				 *       dans refonte_defauts_trouves.md.
				 */
				bool Open(const char *path, int32 width, int32 height, int32 fpsNum, int32 fpsDen, int32 qscale = 8,
						  int32 gop = 12);

				/**
				 * @fn WriteFrame
				 * @brief Encode une image (I en début de gop, P sinon) et l'écrit ; l'en-tête de séquence précède la
				 *        première.
				 * @param pixels width x height pixels, lignes de haut en bas, dans la disposition fmt.
				 * @param fmt NK_VideoInputFormat_RGBA32 (4 octets par pixel), ou une disposition à 3 octets par pixel.
				 * @return Faux si l'encodeur n'est pas ouvert ou si pixels est nul ; vrai sinon.
				 */
				bool WriteFrame(const uint8 *pixels, NkVideoInputFormat fmt);

				/**
				 * @fn Close
				 * @brief Écrit le code de fin de séquence, ferme le fichier et libère les plans.
				 * @return Faux si l'encodeur n'était pas ouvert ; vrai sinon.
				 */
				bool Close();

				/**
				 * @fn IsOpen
				 * @brief Dit si l'encodeur est ouvert.
				 * @return Vrai entre un Open réussi et Close.
				 */
				bool IsOpen() const {
					return mOpen;
				}

				/**
				 * @fn FrameCount
				 * @brief Le nombre d'images écrites depuis Open.
				 * @return Le compteur.
				 */
				int32 FrameCount() const {
					return mFrame;
				}

			private:
				NkFile mFile;
				int32 mWidth = 0, mHeight = 0; // dimensions réelles
				int32 mMbW = 0, mMbH = 0;	   // en macroblocs (padding multiple de 16)
				int32 mFpsNum = 25, mFpsDen = 1;
				int32 mQScale = 8;
				int32 mGop = 12;
				int32 mFrame = 0;
				bool mOpen = false;
				bool mWroteSeq = false;

				// Plans YCbCr source (padded aux multiples de 16 / 8 pour la chroma).
				uint8 *mY = nullptr, *mCb = nullptr, *mCr = nullptr;
				// Reconstruction de la trame courante (devient la référence de la suivante).
				uint8 *mRecY = nullptr, *mRecCb = nullptr, *mRecCr = nullptr;
				// Référence (reconstruction de la trame précédente) pour la compensation de mouvement.
				uint8 *mRefY = nullptr, *mRefCb = nullptr, *mRefCr = nullptr;
				int32 mLumaW = 0, mLumaH = 0, mChromaW = 0, mChromaH = 0;

				void WriteSequenceHeader(NkBitWriter &bw);
				void WriteGopHeader(NkBitWriter &bw);
				void EncodePictureI(NkBitWriter &bw, int32 temporalRef);
				void EncodePictureP(NkBitWriter &bw, int32 temporalRef);
				// Encode un bloc INTRA + reconstruit dans `rec`. Renvoie rien.
				void EncodeIntraBlock(NkBitWriter &bw, const uint8 *plane, int32 planeW, int32 x0, int32 y0, bool luma,
									  int32 &dcPred, uint8 *rec);
				void ConvertToYuv(const uint8 *pixels, NkVideoInputFormat fmt);
				void Flush(NkBitWriter &bw);
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKMPEG1ENCODER_H__
