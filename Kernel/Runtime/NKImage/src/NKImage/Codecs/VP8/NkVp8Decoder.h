/**
 * @file NkVp8Decoder.h
 * @brief Décodeur VP8 (RFC 6386) : en-têtes d'image, modes des macroblocs, coefficients,
 *        reconstruction et filtre de boucle, sans bibliothèque standard.
 * @details (12/12/2026) Descendu de NKMedia/Codecs/Video/VP8 vers NKImage/Codecs/VP8 : une image
 *          WebP avec pertes EST une image clé VP8, et NKMedia dépend de NKImage, pas l'inverse.
 *          Les vidéos s'en servent toujours, par les en-têtes de renvoi restés dans NKMedia.
 *
 *          Décodeur vidéo VP8 (RFC 6386) : from-scratch, zero-STL, namespace nkentseu::media.
 *          ⚠️ CHANTIER EN COURS (démarré 2026-07-21) : construit brique par brique, comme le
 *          décodeur H.264 (voir Codecs/Video/H264/). État actuel : brique 1 (décodeur booléen,
 *          NkVp8BoolDecoder.h) + brique 2 (cette brique : en-tête non compressé, "frame tag"
 *          et démarrage du décodeur booléen sur la 1ère partition). Reste : en-tête compressé
 *          complet (segmentation, filtre de boucle, quantification, probabilités de token/mv
 *          §9), prédiction intra (16x16/4x4/chroma), prédiction inter (vecteurs de mouvement +
 *          interpolation sous-pel 6-tap), transformée (WHT DC + IDCT 4x4), filtre de boucle.
 *          Ne PAS prétendre décoder d'images tant que ces briques ne sont pas livrées.
 * @ingroup NKImage
 * @note Une image WebP avec pertes est une image clé VP8 : NkWebPDecoder s'appuie sur ce
 *       fichier. Les fonctions suivent l'ordre du flux : NkVp8ParseFrameTag, puis
 *       NkVp8ParseCompressedHeader, puis les modes, les coefficients et la reconstruction.
 *       Le bandeau « CHANTIER EN COURS » ci-dessus date de juillet 2026 et est dépassé :
 *       NkVp8DecodeStillImage et NkVp8DecodeFrame rendent aujourd'hui des pixels (limites
 *       de NkVp8DecodeFrame dans son propre bloc).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKIMAGE_NKVP8DECODER_H__
#define __NKENTSEU_NKIMAGE_NKVP8DECODER_H__

#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKImage/Codecs/VP8/NkVp8BoolDecoder.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkVp8FrameTag
		 * @brief En-tête NON compressé d'une image VP8 (§9.1) : 3 octets communs, et 7 de plus
		 *        pour une image clé.
		 * @note Convention RFC : le bit 0 du « frame tag » vaut 0 pour une image CLÉ (inversé
		 *       par rapport à l'intuition). Le champ keyFrame est déjà normalisé (true = image
		 *       clé). width, height, horizScale et vertScale ne sont remplis que pour une image
		 *       clé.
		 */
		struct NkVp8FrameTag {
				bool keyFrame = false; ///< true pour une image clé (décodable seule)
				int32 version = 0; ///< Version du flux (choisit le filtre de reconstruction et le filtre de boucle)
				bool showFrame = false; ///< true si l'image doit être affichée
				uint32 firstPartSize = 0; ///< taille en octets de la 1ère partition (compressée)
				// Présents uniquement si keyFrame :
				int32 width = 0, height = 0; ///< Dimensions de l'image, en pixels (image clé seulement)
				int32 horizScale = 0, vertScale = 0; ///< 2 bits chacun (§9.1, mise à l'échelle d'affichage)
				usize headerSize = 0;				 ///< taille totale de CET en-tête non compressé (3 ou 10 octets)
		};

		/**
		 * @fn NkVp8ParseFrameTag
		 * @brief Lit le « frame tag » (en-tête non compressé) au début de CHAQUE image VP8.
		 * @param data Octets de l'image VP8, à partir de son premier octet (non possédés).
		 * @param size Nombre d'octets lisibles dans data.
		 * @param out Reçoit les champs lus ; headerSize vaut 3 (image non clé) ou 10 (clé).
		 * @return false si size < 3, ou, pour une image clé, si size < 10 ou si le code de
		 *         départ 0x9D 0x01 0x2A est absent ; true sinon.
		 * @note Ne touche PAS au décodeur booléen : lecture directe d'octets, en petit-boutiste
		 *       sur 24 puis 16 bits. Fonction pure, sans état : utilisable depuis plusieurs fils.
		 */
		inline bool NkVp8ParseFrameTag(const uint8 *data, usize size, NkVp8FrameTag &out) {
			if (size < 3)
				return false;
			const uint32 tmp = (uint32)data[0] | ((uint32)data[1] << 8) | ((uint32)data[2] << 16);
			out.keyFrame = (tmp & 0x1u) == 0; // 0 = clé (§9.1)
			out.version = (int32)((tmp >> 1) & 0x7u);
			out.showFrame = ((tmp >> 4) & 0x1u) != 0;
			out.firstPartSize = (tmp >> 5) & 0x7FFFFu; // 19 bits
			if (!out.keyFrame) {
				out.headerSize = 3;
				return true;
			}
			if (size < 10)
				return false;
			if (data[3] != 0x9D || data[4] != 0x01 || data[5] != 0x2A)
				return false; // start code absent -> pas un flux VP8 clé valide
			const uint32 w16 = (uint32)data[6] | ((uint32)data[7] << 8);
			const uint32 h16 = (uint32)data[8] | ((uint32)data[9] << 8);
			out.width = (int32)(w16 & 0x3FFFu);
			out.horizScale = (int32)(w16 >> 14);
			out.height = (int32)(h16 & 0x3FFFu);
			out.vertScale = (int32)(h16 >> 14);
			out.headerSize = 10;
			return true;
		}

		/**
		 * @struct NkVp8FrameContext
		 * @brief Probabilités « courantes » du décodage (§9.7 et §16, d'après entropymode.c et
		 *        entropymv.c) : état PERSISTANT d'une image à l'autre.
		 * @note Remis aux tables par défaut sur CHAQUE image clé (NkVp8ResetFrameContext) ;
		 *       modifié EN PLACE par l'en-tête compressé de chaque image (token_prob_update
		 *       §13.4 et, pour les images non clés, ymode_prob, uv_mode_prob et mvc).
		 *       Attention au repli refresh_entropy_probs == 0 : l'appelant sauvegarde une COPIE
		 *       avant d'appeler le parseur et la restaure après le décodage complet de l'image
		 *       si header.refreshEntropyProbs vaut false. Le parseur ne fait QUE la modification
		 *       « pour cette image », pas la logique de repli.
		 */
		struct NkVp8FrameContext {
				/// @brief Probabilités des coefficients : [type de bloc][bande][contexte][nœud de l'arbre]
				uint8 coefProbs[4][8][3][11];
				uint8 yModeProb[4]; ///< Probabilités du mode de luminance 16x16 (images non clés)
				uint8 uvModeProb[3]; ///< Probabilités du mode de chrominance (images non clés)
				uint8 mvContext[2][19]; ///< Probabilités des vecteurs de mouvement : [ligne, colonne][nœud]
		};

		/**
		 * @fn NkVp8ResetFrameContext
		 * @brief Remet les probabilités aux tables par défaut de la RFC 6386.
		 * @param fc Contexte à réinitialiser, entièrement réécrit.
		 * @note NkVp8ParseCompressedHeader l'appelle déjà lui-même sur chaque image clé.
		 */
		void NkVp8ResetFrameContext(NkVp8FrameContext &fc);

		/**
		 * @struct NkVp8Segmentation
		 * @brief État de segmentation (§9.3), persistant d'une image à l'autre.
		 * @note Seuls les champs mis à jour par l'image courante changent (voir
		 *       updateMbSegmentationData et updateMbSegmentationMap dans NkVp8FrameHeader).
		 */
		struct NkVp8Segmentation {
				bool absDelta = false;		  ///< false = SEGMENT_DELTADATA, true = SEGMENT_ABSDATA
				int32 featureData[2][4] = {}; ///< [0]=quant,[1]=loop filter ; par segment (4 max)
				uint8 segmentTreeProbs[3] = {255, 255, 255}; ///< Probabilités de l'arbre des identifiants de segment
		};

		/**
		 * @struct NkVp8LoopFilterDeltas
		 * @brief Écarts du filtre de boucle par image de référence et par mode (§9.4),
		 *        persistants d'une image à l'autre.
		 */
		struct NkVp8LoopFilterDeltas {
				int8 refLfDeltas[4] = {};  ///< [intra, last, golden, altref]
				int8 modeLfDeltas[4] = {}; ///< [B_PRED, ZEROMV, MV, SPLITMV]
		};

		/**
		 * @struct NkVp8FrameHeader
		 * @brief Champs TRANSITOIRES de l'en-tête compressé d'UNE image (§9.2 à §9.11).
		 * @note Ils ne persistent pas tels quels : certains, comme les écarts de quantification,
		 *       repartent de zéro à chaque image puisqu'ils sont eux-mêmes lus dans l'en-tête.
		 */
		struct NkVp8FrameHeader {
				// Clé uniquement (§9.2) :
				int32 colorSpace = 0; ///< Espace de couleur annoncé par l'image clé
				/// @brief 0 : le décodeur borne les pixels ; 1 : l'encodeur garantit qu'ils sont déjà dans les bornes
				int32 clampingType = 0;
				// Segmentation (§9.3) :
				bool segmentationEnabled = false; ///< true si l'image utilise des segments
				/// @brief true si la carte des segments est mise à jour dans cette image
				bool updateMbSegmentationMap = false;
				/// @brief true si les données des segments sont mises à jour dans cette image
				bool updateMbSegmentationData = false;
				// Filtre de boucle (§9.4) :
				int32 filterType = 0; ///< 0 = normal, 1 = simple
				int32 filterLevel = 0; ///< Force du filtre de boucle, de 0 à 63 (0 : pas de filtre)
				int32 sharpnessLevel = 0; ///< Netteté du filtre de boucle, de 0 à 7
				/// @brief true si les ajustements du filtre par référence et par mode sont actifs
				bool lfDeltaEnabled = false;
				bool lfDeltaUpdate = false; ///< true si ces ajustements sont mis à jour dans cette image
				// Partitions (§9.5) :
				/// @brief Logarithme en base 2 du nombre de partitions de coefficients (1, 2, 4 ou 8 partitions)
				int32 log2NbrOfDctPartitions = 0;
				// Quantification (§9.6) :
				int32 baseQIndex = 0; ///< Indice de quantification de base, de 0 à 127
				/// @brief Écarts d'indice de quantification pour Y1 DC, Y2 DC, Y2 AC, UV DC et UV AC
				int32 y1dcDeltaQ = 0, y2dcDeltaQ = 0, y2acDeltaQ = 0, uvdcDeltaQ = 0, uvacDeltaQ = 0;
				// Rafraîchissement des tampons de référence (§9.7, non-clé uniquement) :
				bool refreshGolden = false; ///< true si l'image remplace le tampon doré
				bool refreshAltRef = false; ///< true si l'image remplace le tampon de référence alternative
				int32 copyBufferToGf = 0; ///< Copie vers le tampon doré quand il n'est pas remplacé (0 : aucune)
				/// @brief Copie vers le tampon de référence alternative quand il n'est pas remplacé (0 : aucune)
				int32 copyBufferToArf = 0;
				bool signBiasGolden = false; ///< Biais de signe des vecteurs pour la référence dorée
				bool signBiasAltRef = false; ///< Biais de signe des vecteurs pour la référence alternative
				/// @brief false : les probabilités d'avant l'image sont rétablies après elle
				bool refreshEntropyProbs = false;
				bool refreshLastFrame = false; ///< toujours vrai sur une image clé
				// Skip de coefficients (§9.10) :
				bool mbNoSkipCoeff = false; ///< true si chaque macrobloc dit s'il a des coefficients
				int32 probSkipFalse = 0; ///< Probabilité qu'un macrobloc n'ait pas de coefficients
				// Probabilités de mode/référence inter (§9.9, non-clé uniquement) :
				/// @brief Probabilités d'un macrobloc intra, de la référence précédente et de la référence dorée
				int32 probIntra = 0, probLast = 0, probGf = 0;
		};

		/**
		 * @fn NkVp8ParseCompressedHeader
		 * @brief Lit l'en-tête compressé COMPLET (§9.2 à §9.11, tout ce qui précède le premier
		 *        macrobloc) : segmentation, filtre de boucle, partitions, quantification,
		 *        rafraîchissement, probabilités des jetons, saut de coefficients et, pour une
		 *        image non clé, probabilités de mode et de référence.
		 * @param bd Décodeur booléen déjà initialisé sur la 1ère partition (voir
		 *        NkVp8BoolDecoder::Init) ; il avance jusqu'au premier macrobloc.
		 * @param keyFrame true pour une image clé (valeur lue par NkVp8ParseFrameTag).
		 * @param out Reçoit les champs de cette image ; remis à zéro avant la lecture.
		 * @param fc Probabilités persistantes, modifiées EN PLACE (coefProbs par
		 *        kVp8CoefUpdateProbs ; yModeProb, uvModeProb et mvContext sur une image non
		 *        clé) ; remises aux valeurs par défaut sur une image clé.
		 * @param seg Segmentation persistante, mise à jour si l'en-tête le demande ; remise à
		 *        zéro sur une image clé.
		 * @param lfDeltas Écarts du filtre de boucle persistants ; remis à zéro sur une image clé.
		 * @return Toujours true dans l'état actuel : un flux tronqué n'est pas détecté ici, le
		 *         décodeur booléen lit alors des zéros.
		 */
		bool NkVp8ParseCompressedHeader(NkVp8BoolDecoder &bd, bool keyFrame, NkVp8FrameHeader &out,
										NkVp8FrameContext &fc, NkVp8Segmentation &seg, NkVp8LoopFilterDeltas &lfDeltas);

		// ── Modes de prédiction (§8.2, §11) ──────────────────────────────────────────
		/**
		 * @enum (anonyme : constantes des modes de prédiction VP8)
		 * @brief Constantes des modes de prédiction (§8.2, §11) : modes de macrobloc intra et
		 *        inter, images de référence, et modes des sous-blocs 4×4.
		 * @note Ces valeurs sont NORMATIVES : elles INDEXENT directement les tables de
		 *       probabilités extraites (kVp8KfBModeProb[above][left]…). L'ordre vient des
		 *       énumérations MB_PREDICTION_MODE et B_PREDICTION_MODE de la référence libvpx
		 *       (blockd.h) ; il est vérifié PAR SCRIPT lors de la génération de NkVp8Tables.inc
		 *       (assertions dans extract.py : un réordonnancement en amont casserait la
		 *       génération au lieu de passer inaperçu). Ne pas les renuméroter.
		 */
		enum : uint8 {
			// Modes de macrobloc (luma 16×16, et chroma qui n'en utilise que les 4 premiers).
			kVp8MbDcPred = 0, ///< Prédiction par la moyenne des voisins
			kVp8MbVPred = 1, ///< Prédiction verticale (ligne du dessus recopiée)
			kVp8MbHPred = 2, ///< Prédiction horizontale (colonne de gauche recopiée)
			kVp8MbTmPred = 3, ///< Prédiction TrueMotion (gradient à partir du coin)
			kVp8MbBPred = 4, ///< luma en 16 sous-blocs 4×4, chacun son propre mode
			// Modes INTER (images non-clés uniquement ; suite du même enum normatif).
			kVp8MbNearestMv = 5, ///< Inter : vecteur du meilleur voisin
			kVp8MbNearMv = 6, ///< Inter : vecteur du second voisin
			kVp8MbZeroMv = 7, ///< Inter : vecteur nul
			kVp8MbNewMv = 8, ///< Inter : vecteur neuf, lu dans le flux
			kVp8MbSplitMv = 9, ///< Inter : un vecteur par partie du macrobloc
			// Images de référence.
			kVp8RefIntra = 0, ///< Référence : aucune (macrobloc intra)
			kVp8RefLast = 1, ///< Référence : image précédente
			kVp8RefGolden = 2, ///< Référence : image dorée
			kVp8RefAltRef = 3, ///< Référence : image de référence alternative
			// Modes de sous-bloc 4×4 (B_PRED).
			kVp8BDcPred = 0, ///< Sous-bloc : moyenne des voisins
			kVp8BTmPred = 1, ///< Sous-bloc : TrueMotion
			kVp8BVePred = 2, ///< Sous-bloc : verticale lissée
			kVp8BHePred = 3, ///< Sous-bloc : horizontale lissée
			kVp8BLdPred = 4, ///< Sous-bloc : diagonale vers le bas à gauche
			kVp8BRdPred = 5, ///< Sous-bloc : diagonale vers le bas à droite
			kVp8BVrPred = 6, ///< Sous-bloc : verticale inclinée à droite
			kVp8BVlPred = 7, ///< Sous-bloc : verticale inclinée à gauche
			kVp8BHdPred = 8, ///< Sous-bloc : horizontale inclinée vers le bas
			kVp8BHuPred = 9, ///< Sous-bloc : horizontale inclinée vers le haut
		};

		/**
		 * @struct NkVp8Mv
		 * @brief Vecteur de mouvement : row est la composante verticale, col l'horizontale.
		 * @note VP8 code TOUT en unités de 1/8 de pixel : les composantes décodées (§17) sont
		 *       multipliées par 2, donc de fait au quart de pixel pour la luminance.
		 */
		struct NkVp8Mv {
				/// @brief Composantes verticale (row) et horizontale (col), dans l'unité décrite ci-dessus
				int16 row = 0, col = 0;

				/**
				 * @fn IsZero
				 * @brief Dit si le vecteur est nul.
				 * @return true si row et col valent 0.
				 */
				bool IsZero() const {
					return row == 0 && col == 0;
				}

				/**
				 * @fn Same
				 * @brief Compare deux vecteurs composante par composante.
				 * @param o Vecteur à comparer.
				 * @return true si row et col sont égaux dans les deux vecteurs.
				 */
				bool Same(const NkVp8Mv &o) const {
					return row == o.row && col == o.col;
				}
		};

		/**
		 * @struct NkVp8MbModeInfo
		 * @brief Modes d'UN macrobloc : intra seulement sur une image clé ; intra OU inter, avec
		 *        vecteurs de mouvement, sur une image non clé.
		 */
		struct NkVp8MbModeInfo {
				uint8 yMode = kVp8MbDcPred; ///< DC..B_PRED (intra) ou NEARESTMV..SPLITMV (inter)
				uint8 uvMode = kVp8MbDcPred; ///< Mode de prédiction de la chrominance
				uint8 segmentId = 0; ///< Segment du macrobloc, de 0 à 3
				uint8 skipCoeff = 0; ///< 1 si le macrobloc n'a aucun coefficient
				uint8 refFrame = kVp8RefIntra; ///< Image de référence (kVp8RefIntra pour un macrobloc intra)
				uint8 partitioning = 0; ///< SPLITMV : 0=16×8, 1=8×16, 2=8×8, 3=4×4
				uint8 needClampMvs = 0; ///< 1 si les vecteurs doivent être bornés à l'image
				uint8 bModes[16] = {}; ///< intra B_PRED : mode de chaque sous-bloc
				NkVp8Mv mv;			   ///< MV du macrobloc (SPLITMV : celui du sous-bloc 15)
				NkVp8Mv bmv[16];	   ///< MV par sous-bloc 4×4 (uniformes hors SPLITMV)
		};

		// §11.3 : décode les modes de TOUS les macroblocs d'une image CLÉ depuis la 1ère
		// partition (à appeler juste après `NkVp8ParseCompressedHeader`, le décodeur booléen
		// étant positionné là où celui-ci l'a laissé).
		//
		// ⚠️ Disposition de `out` : tableau AVEC BORDURE, `stride = mbCols + 1`, taille
		// `(mbRows + 1) * stride`. Le macrobloc (r,c) est à l'index `(r + 1) * stride + (c + 1)`.
		// La 1ère ligne et la 1ère colonne sont une bordure laissée à zéro : elle rend les
		// voisins HORS IMAGE naturellement égaux à DC_PRED/B_DC_PRED, exactement ce que la
		// spec demande, SANS test de bord dans le chemin chaud (même astuce que libvpx, qui
		// alloue `mip` puis décale `mi = mip + stride + 1`).
		//
		// Les modes des sous-blocs 4×4 sont décodés avec un contexte (mode du sous-bloc
		// AU-DESSUS, mode du sous-bloc À GAUCHE) qui traverse les frontières de macrobloc
		// d'où la nécessité de garder tout le tableau, pas seulement le MB courant.
		/**
		 * @fn NkVp8DecodeKeyFrameModes
		 * @brief Décode les modes de TOUS les macroblocs d'une image CLÉ depuis la 1ère
		 *        partition (§11.3).
		 * @param bd Décodeur booléen laissé par NkVp8ParseCompressedHeader, juste avant le
		 *        premier macrobloc ; il avance jusqu'à la fin des modes.
		 * @param hdr En-tête de l'image (segmentation, saut de coefficients).
		 * @param seg Segmentation de l'image (probabilités de l'arbre des segments).
		 * @param mbCols Nombre de macroblocs par ligne, (largeur + 15) / 16.
		 * @param mbRows Nombre de lignes de macroblocs, (hauteur + 15) / 16.
		 * @param out Vidé puis redimensionné à (mbRows + 1) × (mbCols + 1) : tableau AVEC
		 *        BORDURE décrit ci-dessus ; le macrobloc (r, c) est à l'indice
		 *        (r + 1) × (mbCols + 1) + (c + 1).
		 * @return false si mbCols ou mbRows vaut 0 ou moins ; true sinon.
		 */
		bool NkVp8DecodeKeyFrameModes(NkVp8BoolDecoder &bd, const NkVp8FrameHeader &hdr, const NkVp8Segmentation &seg,
									  int32 mbCols, int32 mbRows, NkVector<NkVp8MbModeInfo> &out);

		// ── Résidus / coefficients (§13) ─────────────────────────────────────────────
		/**
		 * @struct NkVp8EntropyContext
		 * @brief Contexte d'entropie d'UN macrobloc : 4 (Y) + 2 (U) + 2 (V) + 1 (Y2) = 9
		 *        entrées, chacune à 0 ou 1 selon que le bloc 4×4 correspondant avait des
		 *        coefficients.
		 * @note Le contexte d'un bloc est la SOMME de ses voisins du dessus et de gauche (0 à 2) :
		 *       il faut donc un contexte « au-dessus » PAR COLONNE de macroblocs (persistant sur
		 *       toute l'image) et un contexte « à gauche » remis à zéro au début de chaque ligne.
		 */
		struct NkVp8EntropyContext {
				uint8 v[9] = {}; ///< Marque « non vide » des blocs voisins : 4 Y, 2 U, 2 V, 1 Y2
		};

		/**
		 * @struct NkVp8MbCoeffs
		 * @brief Coefficients quantifiés d'un macrobloc : 25 blocs 4×4 (0 à 15 = Y, 16 à 19 = U,
		 *        20 à 23 = V, 24 = Y2).
		 * @note Le bloc Y2 porte les DC des 16 blocs Y, transformés par WHT ; il n'existe que si
		 *       le macrobloc n'est PAS en B_PRED. eobs[b] vaut la position du dernier
		 *       coefficient non nul plus 1 (0 = bloc vide).
		 */
		struct NkVp8MbCoeffs {
				int16 coeffs[25][16] = {}; ///< Coefficients de chaque bloc, dans l'ordre du flux
				uint8 eobs[25] = {}; ///< Pour chaque bloc, position du dernier coefficient non nul plus 1
		};

		/**
		 * @fn NkVp8DecodeMbTokens
		 * @brief Décode les coefficients d'UN macrobloc depuis une partition de jetons (§13.3).
		 * @param bd Décodeur booléen de la partition de jetons de cette ligne de macroblocs.
		 * @param fc Probabilités courantes (coefProbs).
		 * @param isBPred true si le macrobloc est en B_PRED (pas de bloc Y2).
		 * @param above Contexte du dessus pour cette colonne, mis à jour EN PLACE.
		 * @param left Contexte de gauche pour cette ligne, mis à jour EN PLACE.
		 * @param out Reçoit les coefficients et les eobs des 25 blocs.
		 * @return eobTotal : somme des eobs, avec la convention libvpx de -16 sur le bloc Y2 ;
		 *         la référence s'en sert pour sauter le filtre de boucle quand il vaut 0.
		 */
		int32 NkVp8DecodeMbTokens(NkVp8BoolDecoder &bd, const NkVp8FrameContext &fc, bool isBPred,
								  NkVp8EntropyContext &above, NkVp8EntropyContext &left, NkVp8MbCoeffs &out);

		/**
		 * @fn NkVp8ResetMbTokenContext
		 * @brief Remet à zéro le contexte d'un macrobloc SAUTÉ (mb_skip_coeff, §13.1).
		 * @param isBPred true si le macrobloc est en B_PRED.
		 * @param above Contexte du dessus de la colonne, modifié EN PLACE.
		 * @param left Contexte de gauche de la ligne, modifié EN PLACE.
		 * @note Subtilité normative : les 8 premières entrées (Y, U, V) sont toujours remises à
		 *       zéro, mais l'entrée Y2 (indice 8) ne l'est QUE si le macrobloc possède un bloc Y2
		 *       (donc PAS en B_PRED) ; sinon elle garde sa valeur précédente.
		 */
		void NkVp8ResetMbTokenContext(bool isBPred, NkVp8EntropyContext &above, NkVp8EntropyContext &left);

		/**
		 * @struct NkVp8ResidualStats
		 * @brief Statistiques de validation du décodage des résidus d'une image complète.
		 */
		struct NkVp8ResidualStats {
				int64 nonZeroCoeffs = 0; ///< Nombre de coefficients non nuls décodés
				int64 eobTotal = 0; ///< Somme des eobs de tous les blocs
				int32 skippedMbs = 0; ///< Macroblocs sans coefficients
				int32 decodedMbs = 0; ///< Macroblocs décodés
				int32 minCoeff = 0; ///< Plus petit coefficient rencontré
				int32 maxCoeff = 0; ///< Plus grand coefficient rencontré
		};

		/**
		 * @fn NkVp8DecodeKeyFrameResiduals
		 * @brief Parcourt tous les macroblocs d'une image clé et décode leurs résidus, pour
		 *        valider une partition de jetons et en tirer des statistiques.
		 * @param bd Décodeur booléen de la partition de jetons (distincte de la 1ère partition,
		 *        qui portait l'en-tête et les modes).
		 * @param fc Probabilités courantes.
		 * @param mbInfo Modes rendus par NkVp8DecodeKeyFrameModes (tableau avec bordure).
		 * @param mbCols Nombre de macroblocs par ligne.
		 * @param mbRows Nombre de lignes de macroblocs.
		 * @param stats Remis à zéro puis rempli.
		 * @return false si mbCols ou mbRows vaut 0 ou moins, ou si mbInfo est plus petit que
		 *         (mbRows + 1) × (mbCols + 1) ; true sinon.
		 * @note Les coefficients ne sont PAS conservés. La fonction ne vérifie pas elle-même que
		 *       la partition est consommée exactement : l'appelant le contrôle sur bd.
		 */
		bool NkVp8DecodeKeyFrameResiduals(NkVp8BoolDecoder &bd, const NkVp8FrameContext &fc,
										  const NkVector<NkVp8MbModeInfo> &mbInfo, int32 mbCols, int32 mbRows,
										  NkVp8ResidualStats &stats);

		// ── Reconstruction (§14 déquantification, §14.3-14.4 transformées, §12 intra) ──
		/**
		 * @struct NkVp8Image
		 * @brief Image reconstruite en YUV 4:2:0, plans AVEC BORDURE (1 pixel à gauche, 1 ligne
		 *        au-dessus, et une marge à droite).
		 * @note La bordure porte les valeurs normatives 127 (ligne du dessus) et 129 (colonne de
		 *       gauche), voisins « virtuels » des macroblocs de bord : les prédicteurs V, H et TM
		 *       s'appliquent ainsi sans cas particulier sur les bords. Les plans sont possédés
		 *       par l'image (NkVector) ; Y(), U() et V() pointent sur le pixel (0, 0), à
		 *       parcourir avec yStride ou uvStride.
		 */
		struct NkVp8Image {
				NkVector<uint8> y, u, v; ///< Plans de luminance et de chrominance, bordure comprise
				int32 yStride = 0, uvStride = 0; ///< Pas d'une ligne à la suivante, en octets, pour Y et pour U et V
				int32 width = 0, height = 0;	 ///< dimensions AFFICHÉES (peuvent ne pas être
				int32 mbCols = 0, mbRows = 0;	 ///< multiples de 16 ; le buffer, lui, l'est)
				int32 yOrigin = 0, uvOrigin = 0; ///< décalage du pixel (0,0) dans le vecteur

				/**
				 * @fn Y
				 * @brief Accès en écriture au plan de luminance.
				 * @return Pointeur sur le pixel Y (0, 0), dans la bordure non comprise ; il reste
				 *         valable tant que y n'est pas redimensionné.
				 */
				uint8 *Y() {
					return y.Data() + yOrigin;
				}

				/**
				 * @fn U
				 * @brief Accès en écriture au plan de chrominance U (moitié de largeur et de
				 *        hauteur).
				 * @return Pointeur sur le pixel U (0, 0) ; valable tant que u n'est pas
				 *         redimensionné.
				 */
				uint8 *U() {
					return u.Data() + uvOrigin;
				}

				/**
				 * @fn V
				 * @brief Accès en écriture au plan de chrominance V (moitié de largeur et de
				 *        hauteur).
				 * @return Pointeur sur le pixel V (0, 0) ; valable tant que v n'est pas
				 *         redimensionné.
				 */
				uint8 *V() {
					return v.Data() + uvOrigin;
				}

				/**
				 * @fn Y
				 * @brief Accès en lecture au plan de luminance.
				 * @return Pointeur sur le pixel Y (0, 0).
				 */
				const uint8 *Y() const {
					return y.Data() + yOrigin;
				}

				/**
				 * @fn U
				 * @brief Accès en lecture au plan de chrominance U.
				 * @return Pointeur sur le pixel U (0, 0).
				 */
				const uint8 *U() const {
					return u.Data() + uvOrigin;
				}

				/**
				 * @fn V
				 * @brief Accès en lecture au plan de chrominance V.
				 * @return Pointeur sur le pixel V (0, 0).
				 */
				const uint8 *V() const {
					return v.Data() + uvOrigin;
				}
		};

		/**
		 * @struct NkVp8Dequant
		 * @brief Facteurs de déquantification d'un macrobloc (§14.1) : un facteur DC ([0]) et un
		 *        facteur AC ([1]) pour chaque type de plan (Y1, Y2, UV).
		 */
		struct NkVp8Dequant {
				int16 y1[2] = {}; ///< [0] = DC, [1] = AC
				int16 y2[2] = {}; ///< Facteurs du plan Y2 : [0] = DC, [1] = AC
				int16 uv[2] = {}; ///< Facteurs des plans U et V : [0] = DC, [1] = AC
		};

		/**
		 * @fn NkVp8ComputeDequant
		 * @brief Calcule les facteurs de déquantification à partir d'un indice de quantification
		 *        et des écarts lus dans l'en-tête.
		 * @param hdr En-tête de l'image (y1dcDeltaQ, y2dcDeltaQ, y2acDeltaQ, uvdcDeltaQ,
		 *        uvacDeltaQ).
		 * @param qIndex Indice de base, ramené entre 0 et 127 ; chaque indice décalé l'est aussi.
		 * @param out Reçoit les six facteurs.
		 * @note Règles normatives appliquées : DC de Y2 doublé, AC de Y2 multiplié par 155/100
		 *       et au moins 8, DC de la chrominance plafonné à 132.
		 */
		void NkVp8ComputeDequant(const NkVp8FrameHeader &hdr, int32 qIndex, NkVp8Dequant &out);

		/**
		 * @fn NkVp8ReconstructKeyFrame
		 * @brief Décode une image CLÉ complète en pixels, avec une seule partition de jetons et
		 *        sans segmentation.
		 * @param tokenBd Décodeur booléen de l'unique partition de jetons.
		 * @param fc Probabilités courantes.
		 * @param hdr En-tête compressé de l'image.
		 * @param lfDeltas Écarts du filtre de boucle par référence et par mode.
		 * @param mbInfo Modes déjà décodés (NkVp8DecodeKeyFrameModes).
		 * @param width Largeur affichée, en pixels.
		 * @param height Hauteur affichée, en pixels.
		 * @param out Image reconstruite, filtre de boucle appliqué.
		 * @return false dans les mêmes cas que la version à plusieurs partitions, notamment si
		 *         l'image est segmentée ; true sinon.
		 * @note Pour chaque macrobloc : prédiction intra et ajout du résidu, puis le FILTRE DE
		 *       BOUCLE (§15, normal ou simple selon l'en-tête) si filterLevel > 0. Appelle la
		 *       version à plusieurs partitions avec une partition et seg nul.
		 */
		bool NkVp8ReconstructKeyFrame(NkVp8BoolDecoder &tokenBd, const NkVp8FrameContext &fc,
									  const NkVp8FrameHeader &hdr, const NkVp8LoopFilterDeltas &lfDeltas,
									  const NkVector<NkVp8MbModeInfo> &mbInfo, int32 width, int32 height,
									  NkVp8Image &out);

		/**
		 * @fn NkVp8ReconstructKeyFrame
		 * @brief Décode une image CLÉ complète en pixels, avec segmentation et plusieurs
		 *        partitions de jetons (ajout du 12/12/2026).
		 * @param tokenBds Tableau des décodeurs booléens, un par partition de jetons : la ligne
		 *        de macroblocs r lit la partition r modulo leur nombre (§9.5).
		 * @param nbTokenBds Nombre de partitions : une puissance de deux, 8 au plus.
		 * @param fc Probabilités courantes.
		 * @param hdr En-tête compressé de l'image.
		 * @param seg Segmentation (§9.3 : jusqu'à quatre réglages de quantification et de
		 *        filtre dans une image) ; peut être nul, l'image est alors refusée si elle est
		 *        segmentée.
		 * @param lfDeltas Écarts du filtre de boucle par référence et par mode.
		 * @param mbInfo Modes déjà décodés (NkVp8DecodeKeyFrameModes).
		 * @param width Largeur affichée, en pixels.
		 * @param height Hauteur affichée, en pixels.
		 * @param out Image reconstruite, filtre de boucle appliqué.
		 * @return false si tokenBds est nul, si nbTokenBds n'est pas une puissance de deux, si
		 *         la taille donne 0 macrobloc, si mbInfo est trop petit, ou si l'image est
		 *         segmentée alors que seg est nul ; true sinon.
		 * @note Les images WebP n'utilisent presque toujours qu'une partition.
		 */
		bool NkVp8ReconstructKeyFrame(NkVp8BoolDecoder *tokenBds, int32 nbTokenBds, const NkVp8FrameContext &fc,
									  const NkVp8FrameHeader &hdr, const NkVp8Segmentation *seg,
									  const NkVp8LoopFilterDeltas &lfDeltas, const NkVector<NkVp8MbModeInfo> &mbInfo,
									  int32 width, int32 height, NkVp8Image &out);

		/**
		 * @fn NkVp8DecodeStillImage
		 * @brief Décode une image CLÉ seule, d'un bout à l'autre : c'est le contenu du morceau
		 *        « VP8 » d'un fichier WebP (ajout du 12/12/2026).
		 * @param data Octets de l'image VP8 (non possédés, lus seulement).
		 * @param size Nombre d'octets de data.
		 * @param out Image reconstruite, filtre de boucle appliqué.
		 * @return false si les données sont abîmées ou tronquées : image non clé, version
		 *         au-delà de 3, taille nulle, partition plus longue que les données, ou lecture
		 *         au-delà de la fin d'une partition de plus de 4 octets ; true sinon.
		 * @note Aucun état ne survit à l'appel : fonction utilisable depuis plusieurs fils, chacun
		 *       avec son propre out.
		 */
		bool NkVp8DecodeStillImage(const uint8 *data, usize size, NkVp8Image &out);

		// ── Décodeur complet multi-images (clé + inter) ──────────────────────────────
		/**
		 * @struct NkVp8DecoderState
		 * @brief État persistant d'un flux VP8 d'une image à l'autre : probabilités (avec le
		 *        repli refresh_entropy_probs == 0), segmentation, filtre, et les TROIS tampons
		 *        de référence (last, golden, altref).
		 * @note Chaque tampon de référence garde une bordure étendue de 32 pixels (bords
		 *       répliqués) pour que la compensation de mouvement puisse lire hors de l'image,
		 *       comme la référence. Un état par flux ; il n'est pas protégé contre l'accès
		 *       simultané depuis plusieurs fils.
		 */
		struct NkVp8DecoderState {
				NkVp8FrameContext fc; ///< Probabilités courantes
				NkVp8FrameContext fcSaved; ///< copie pour le repli refresh_entropy_probs == 0
				NkVp8Segmentation seg; ///< Segmentation, qui persiste d'une image à l'autre
				/// @brief Ajustements du filtre de boucle, qui persistent d'une image à l'autre
				NkVp8LoopFilterDeltas lfDeltas;
				/// @brief Tampons de référence : image précédente, dorée, alternative
				NkVp8Image lastFrame, goldenFrame, altRefFrame;
				bool hasKeyFrame = false; ///< true dès qu'une image clé a été décodée
				int32 width = 0, height = 0; ///< Dimensions du flux, données par la dernière image clé
		};

		/**
		 * @fn NkVp8DecodeFrame
		 * @brief Décode UNE image d'un flux (clé ou inter) et met à jour l'état.
		 * @param st État du flux : tampons de référence et probabilités, mis à jour.
		 * @param data Octets de l'image VP8 (non possédés, lus seulement).
		 * @param size Nombre d'octets de data.
		 * @param out Image reconstruite, filtre de boucle appliqué.
		 * @return false sur les cas non gérés ou les données abîmées : version de flux
		 *         différente de 0, segmentation active, plusieurs partitions de jetons, image
		 *         inter avant toute image clé, partition plus longue que les données ; true
		 *         sinon.
		 */
		bool NkVp8DecodeFrame(NkVp8DecoderState &st, const uint8 *data, usize size, NkVp8Image &out);

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKIMAGE_NKVP8DECODER_H__
