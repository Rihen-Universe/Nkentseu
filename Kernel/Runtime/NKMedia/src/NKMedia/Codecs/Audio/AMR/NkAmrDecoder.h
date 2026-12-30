// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkAmrDecoder.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Décodeur AMR-NB (Adaptive Multi-Rate narrowband, 8 kHz) écrit de zéro, et lecteur du format « #!AMR ».
 * @ingroup MediaModule
 * @note Algorithme écrit à la main depuis le texte de 3GPP TS 26.090 v18.0.0 (§ 5 quantification, § 6 synthèse,
 *       § 7 tables 9a à 9h) et TS 26.101 v18.0.0 (format de trame, ordre des bits). Tables normatives extraites
 *       mécaniquement des données officielles (fichiers *.tab de TS 26.073, annexe B de TS 26.101 ; voir
 *       NkAmrTables.inc) ; aucun .c d'algorithme (3GPP, opencore, ffmpeg) n'a été lu ni porté. Calcul en flottant,
 *       non exact au bit près face à la référence en virgule fixe. Conteneur : format de stockage RFC 4867. Les 8
 *       modes de 4,75 à 12,2 kbit/s sont décodés ; SID (FT 8) et NO_DATA (FT 15) rendent du silence (pas de bruit de
 *       confort TS 26.092).
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKAMRDECODER_H__
#define __NKENTSEU_NKMEDIA_NKAMRDECODER_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace media {

		/**
		 * @enum NkAmrMode
		 * @brief Les modes AMR-NB : l'indice est le Frame Type (FT) du conteneur (TS 26.101, table 1a).
		 * @ingroup MediaModule
		 */
		enum NkAmrMode : int32 {
			NK_AmrMode_MR475 = 0, // 4.75 kbit/s
			NK_AmrMode_MR515 = 1, // 5.15 kbit/s
			NK_AmrMode_MR59 = 2,  // 5.90 kbit/s
			NK_AmrMode_MR67 = 3,  // 6.70 kbit/s
			NK_AmrMode_MR74 = 4,  // 7.40 kbit/s
			NK_AmrMode_MR795 = 5, // 7.95 kbit/s
			NK_AmrMode_MR102 = 6, // 10.2 kbit/s
			NK_AmrMode_MR122 = 7, // 12.2 kbit/s
			NK_AmrMode_SID = 8,	  // trame de confort (DTX)
			NK_AmrMode_No_Data = 15
		};

		/**
		 * @struct NkAmrDecoder
		 * @brief Le décodeur AMR-NB : 160 échantillons de 16 bits par trame de 20 ms, et l'état gardé d'une trame
		 *        à l'autre.
		 * @ingroup MediaModule
		 * @note Init doit être appelé avant la première trame : les champs ne sont pas initialisés à la construction.
		 */
		struct NkAmrDecoder {
				static const int32 kFrameSamples = 160; // 20 ms @ 8 kHz
				static const int32 kSubframeSamples = 40;
				static const int32 kLpcOrder = 10;
				static const int32 kPitMax = 143;
				static const int32 kExcHistory = 160; // 143 + 10 (interp) + marge

				// --- État persistant inter-trames ---
				float64 mExc[kExcHistory + kFrameSamples]; // u(n) : passé + trame courante
				float64 mLspOld[kLpcOrder];				   // q̂4(n-1) (domaine cosinus)
				float64 mPastR[kLpcOrder];				   // r̂(n-1) résiduel LSF quantifié (modes SVQ)
				float64 mPastR2[kLpcOrder];				   // r̂(2)(n-1) (mode 12.2, SMQ)
				float64 mEnerHist[4];					   // R̂(n-1..n-4) : erreurs d'énergie (dB) prédicteur MA
				float64 mPrevGp;						   // ĝp du sous-trame précédent (sharpening)
				float64 mPrevOddGp;						   // ĝp du sous-trame impair précédent (MR475)
				float64 mGpHist[5];						   // ĝp courant + 4 passés (anti-sparseness, médiane)
				float64 mGcHist[5];						   // ĝc courant + 4 passés (lissage du gain)
				float64 mPrevGc;						   // ĝc du sous-trame précédent (détection d'attaque)
				int32 mPrevImpNr;						   // anti-sparseness : impNr précédent
				float64 mLspAvg[kLpcOrder];				   // q̄(n) moyenne LSP (lissage gain, eq. 70)
				int32 mDiffCount;						   // trames consécutives avec diff > 0.65
				int32 mNoSmoothHangover;				   // hangover 40 sous-trames (km = 1)
				int32 mPrevT1;							   // lag entier du sous-trame (impair) précédent
				float64 mSynMem[kLpcOrder];				   // mémoire du filtre de synthèse 1/Â(z)
				// Post-filtre adaptatif
				float64 mPfResMem[kLpcOrder]; // mémoire Â(z/γn) (entrée ŝ passée)
				float64 mPfSynMem[kLpcOrder]; // mémoire 1/Â(z/γd)
				float64 mPfTiltMem;			  // mémoire Ht(z)
				float64 mPfAgcGain;			  // βsc (AGC échantillon par échantillon)
				// Filtre passe-haut de sortie (eq. 87)
				float64 mHpX[2];
				float64 mHpY[2];

				/**
				 * @fn Init
				 * @brief Remet le décodeur à l'état de repos (silence) : à appeler avant la première trame.
				 */
				void Init();
				/**
				 * @fn DecodeFrame
				 * @brief Décode une trame de 20 ms.
				 * @param frameType Le Frame Type du conteneur : 0 à 7 pour les modes, 8 (SID), 9 à 14 (réservés), 15
				 *        (NO_DATA).
				 * @param payload Les bits d(j) de la trame, poids fort d'abord, de la taille donnée par PayloadBytes.
				 * @param out Reçoit 160 échantillons de 16 bits.
				 * @return Faux si frameType est négatif ou dépasse 15 ; vrai sinon. Les types 8 à 15 rendent du
				 * silence.
				 */
				bool DecodeFrame(int32 frameType, const nk_uint8 *payload, nk_int16 *out);

				/**
				 * @fn PayloadBytes
				 * @brief La taille de la charge d'une trame dans le format de stockage RFC 4867 (§ 3.6), sans l'octet
				 *        d'en-tête.
				 * @param frameType Le Frame Type.
				 * @return Le nombre d'octets (0 pour les types 12 à 15) ; -1 si frameType est hors de 0 à 15.
				 */
				static int32 PayloadBytes(int32 frameType);

			private:
				struct Subframe; // paramètres décodés d'un sous-trame (interne .cpp)
				void DecodeLsf(int32 mode, const int32 *idx, int32 thirdSign, float64 lspSub[4][kLpcOrder]);
				void LspToLpc(const float64 *lsp, float64 *a);
				void DecodeAdaptive(int32 mode, int32 sf, int32 index, float64 &lagOut, int32 &t0Out);
				void BuildAdaptiveVector(float64 lag, float64 *v);
				void DecodeAlgebraic(int32 mode, int32 sf, const int32 *pos, const int32 *sign, int32 subset,
									 float64 *c);
				void Postfilter(int32 mode, const float64 *a, const float64 *syn, float64 *out);
		};

		// ---------------------------------------------------------------------
		// Lecteur du format de stockage « #!AMR\n » (RFC 4867, mono).
		// Itère les trames (FT + pointeur payload) sans copie.
		// ---------------------------------------------------------------------
		/**
		 * @struct NkAmrFileReader
		 * @brief Le lecteur du format de stockage « #!AMR\n » (RFC 4867, mono) : parcourt les trames sans copie.
		 * @ingroup MediaModule
		 */
		struct NkAmrFileReader {
				const nk_uint8 *mData = nullptr;
				uint64 mSize = 0;
				uint64 mPos = 0;

				/**
				 * @fn Attach
				 * @brief Attache un fichier entier en mémoire et se place sur la première trame.
				 * @param data Les octets du fichier ; l'appelant les garde vivants tant que le lecteur sert.
				 * @param size Leur nombre.
				 * @return Faux si le fichier fait moins de 6 octets ou ne commence pas par « #!AMR\n » ; vrai sinon.
				 */
				bool Attach(const nk_uint8 *data, uint64 size);
				/**
				 * @fn NextFrame
				 * @brief Passe à la trame suivante.
				 * @param ft Reçoit le Frame Type lu dans l'octet d'en-tête.
				 * @param payload Reçoit un pointeur sur la charge, juste après l'octet d'en-tête.
				 * @return Faux à la fin du fichier, ou si la trame est tronquée ; vrai sinon.
				 */
				bool NextFrame(int32 &ft, const nk_uint8 *&payload);
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKAMRDECODER_H__
