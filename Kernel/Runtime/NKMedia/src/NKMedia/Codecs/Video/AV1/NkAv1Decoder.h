/**
 * @file NkAv1Decoder.h
 * @brief Le décodeur AV1 écrit d'après la spécification AOMedia : OBU, en-têtes de séquence et de trame, groupes de
 *        tuiles, trames clés (NkAv1Decoder) et flux complet avec trames inter (NkAv1StreamDecoder).
 * @ingroup MediaModule
 * @note Aucun code dav1d, libaom ni ffmpeg importé ; ces outils servent d'oracle de test. AV1 reprend la structure de
 *       VP9 mais remplace le codeur booléen par un décodeur arithmétique multi-symbole (§8.2). Fait : OBU, décodeur de
 *       symboles, en-têtes, partitions, modes intra, coefficients, transformées, déblocage (trames clés au bit près),
 *       puis les trames inter (pile et champ de vecteurs, modes simples et composés, compensation 8 taps, OBMC,
 *       déformations, CDEF, DPB de 8 emplacements). Refusés proprement : palette, intrabc, restauration de boucle,
 *       superres, film grain, 10 et 12 bits, 4:4:4, 4:2:2, monochrome.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKAV1DECODER_H__
#define __NKENTSEU_NKMEDIA_NKAV1DECODER_H__

#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace media {

		// --- Types d'OBU (§6.2.2, Table "obu_type"). ---
		/**
		 * @enum NkAv1ObuType
		 * @brief Le type d'un OBU (§6.2.2).
		 * @ingroup MediaModule
		 */
		enum NkAv1ObuType : nk_int32 {
			NK_Av1ObuType_Reserved_0 = 0, ///< Valeur réservée.
			NK_Av1ObuType_Sequence_Header = 1, ///< En-tête de séquence.
			NK_Av1ObuType_Temporal_Delimiter = 2, ///< Délimiteur temporel.
			NK_Av1ObuType_Frame_Header = 3, ///< En-tête d'image.
			NK_Av1ObuType_Tile_Group = 4, ///< Groupe de tuiles.
			NK_Av1ObuType_Metadata = 5, ///< Métadonnées.
			NK_Av1ObuType_Frame = 6, ///< frame_header + tile_group combinés
			NK_Av1ObuType_Redundant_Frame_Header = 7, ///< Copie redondante de l'en-tête d'image.
			NK_Av1ObuType_Tile_List = 8, ///< Liste de tuiles.
			NK_Av1ObuType_Padding = 15 ///< Bourrage.
		};

		// --- Types de trame (frame_type, §6.8.2). ---
		/**
		 * @enum NkAv1FrameType
		 * @brief Le type d'une trame (frame_type, §6.8.2).
		 * @ingroup MediaModule
		 */
		enum NkAv1FrameType : nk_int32 {
			NK_Av1FrameType_Key_Frame = 0, ///< Image clé.
			NK_Av1FrameType_Inter_Frame = 1, ///< Image inter.
			NK_Av1FrameType_Intra_Only_Frame = 2, ///< Image intra seule.
			NK_Av1FrameType_Switch_Frame = 3 ///< Image de commutation.
		};

		// En-tête d'un OBU (§5.3.2 obu_header + §5.3.1 taille LEB128).
		/**
		 * @struct NkAv1ObuHeader
		 * @brief L'en-tête d'un OBU (§5.3) et la position de sa charge utile.
		 * @ingroup MediaModule
		 */
		struct NkAv1ObuHeader {
				NkAv1ObuType type = NK_Av1ObuType_Reserved_0; ///< Type de l'unité.
				bool hasSizeField = false; ///< Vrai si la taille est écrite dans l'en-tête.
				bool hasExtension = false; ///< Vrai si l'en-tête porte l'extension.
				int32 temporalId = 0; ///< Couche temporelle.
				int32 spatialId = 0; ///< Couche spatiale.
				usize headerBytes = 0;	 ///< taille de l'en-tête OBU (1 ou 2) + LEB128 taille
				usize payloadSize = 0;	 ///< obu_size (octets de charge utile)
				usize payloadOffset = 0; ///< offset du 1er octet de charge dans le buffer OBU
		};

		// --- Sequence Header OBU (§5.5). Champs nécessaires au décodage. ---
		/**
		 * @struct NkAv1SequenceHeader
		 * @brief Les champs de l'en-tête de séquence (§5.5) utiles au décodage.
		 * @ingroup MediaModule
		 */
		struct NkAv1SequenceHeader {
				int32 seqProfile = 0; ///< 0..2
				bool stillPicture = false; ///< Vrai pour une image fixe.
				bool reducedStillPictureHeader = false; ///< Vrai si l'en-tête d'image fixe réduit est employé.

				/// @brief Timing / decoder model : on parse mais ne conserve que ce qui est utile.
				bool timingInfoPresent = false;
				bool decoderModelInfoPresent = false; ///< Vrai si le modèle de décodeur est présent.
				bool initialDisplayDelayPresent = false; ///< Vrai si le délai d'affichage initial est présent.
				int32 operatingPointsCnt = 1; ///< Nombre de points de fonctionnement.
				int32 operatingPointIdc[32] = {0}; ///< Couches retenues pour chaque point de fonctionnement.
				int32 seqLevelIdx[32] = {0}; ///< Niveau de chaque point de fonctionnement.
				int32 seqTier[32] = {0}; ///< Palier de chaque point de fonctionnement.

				int32 frameWidthBitsMinus1 = 0; ///< Nombre de bits de la largeur d'image, moins un.
				int32 frameHeightBitsMinus1 = 0; ///< Nombre de bits de la hauteur d'image, moins un.
				int32 maxFrameWidthMinus1 = 0; ///< Largeur maximale, moins un.
				int32 maxFrameHeightMinus1 = 0; ///< Hauteur maximale, moins un.

				bool frameIdNumbersPresent = false; ///< Vrai si les images portent un identifiant.
				int32 deltaFrameIdLengthMinus2 = 0; ///< Longueur de l'écart d'identifiant, moins deux.
				int32 additionalFrameIdLengthMinus1 = 0; ///< Longueur supplémentaire de l'identifiant, moins un.

				bool use128x128Superblock = false; ///< Vrai pour des super-blocs de 128 x 128.
				bool enableFilterIntra = false; ///< Autorise le filtrage intra.
				bool enableIntraEdgeFilter = false; ///< Autorise le filtrage des bords intra.

				bool enableInterintraCompound = false; ///< Autorise la prédiction composée inter et intra.
				bool enableMaskedCompound = false; ///< Autorise la composition masquée.
				bool enableWarpedMotion = false; ///< Autorise le mouvement déformé.
				bool enableDualFilter = false; ///< Autorise deux filtres d'interpolation distincts.
				bool enableOrderHint = false; ///< Vrai si les images portent un indice d'ordre.
				bool enableJntComp = false; ///< Autorise la composition pondérée par la distance.
				bool enableRefFrameMvs = false; ///< Autorise les vecteurs de mouvement des références.
				int32 seqForceScreenContentTools = 2; ///< SELECT_SCREEN_CONTENT_TOOLS = 2
				int32 seqForceIntegerMv = 2;		  ///< SELECT_INTEGER_MV = 2
				int32 orderHintBits = 0; ///< Nombre de bits de l'indice d'ordre.

				bool enableSuperres = false; ///< Autorise la super-résolution.
				bool enableCdef = false; ///< Autorise le filtre CDEF.
				bool enableRestoration = false; ///< Autorise la restauration de boucle.

				/// @brief color_config (§5.5.2).
				int32 bitDepth = 8;
				bool mono = false; ///< mono_chrome
				bool colorDescriptionPresent = false; ///< Vrai si la description des couleurs est présente.
				int32 colorPrimaries = 2;		   ///< CP_UNSPECIFIED
				int32 transferCharacteristics = 2; ///< TC_UNSPECIFIED
				int32 matrixCoefficients = 2;	   ///< MC_UNSPECIFIED
				bool colorRangeFull = false; ///< Vrai pour la pleine plage de valeurs.
				int32 subsamplingX = 1; ///< Sous-échantillonnage horizontal de la chrominance.
				int32 subsamplingY = 1; ///< Sous-échantillonnage vertical de la chrominance.
				int32 chromaSamplePosition = 0; ///< Position des échantillons de chrominance.
				bool separateUvDeltaQ = false; ///< Vrai si U et V ont des écarts de quantification distincts.

				bool filmGrainParamsPresent = false; ///< Vrai si des paramètres de grain de film sont présents.
				bool valid = false; ///< Vrai si l'en-tête de séquence a été lu avec succès.
		};

		// --- Loop filter / quantization / segmentation / CDEF / LR / tiles (frame hdr). ---
		/**
		 * @struct NkAv1TileInfo
		 * @brief Le découpage en tuiles d'une trame (tile_info) : colonnes et rangées, en unités MI de 4 pixels.
		 * @ingroup MediaModule
		 */
		struct NkAv1TileInfo {
				int32 tileColsLog2 = 0; ///< Logarithme en base 2 du nombre de colonnes de tuiles.
				int32 tileRowsLog2 = 0; ///< Logarithme en base 2 du nombre de lignes de tuiles.
				int32 tileCols = 1; ///< Nombre de colonnes de tuiles.
				int32 tileRows = 1; ///< Nombre de lignes de tuiles.
				int32 miColStarts[65] = {0}; ///< en unités MI (4px) : début de chaque colonne de tile
				int32 miRowStarts[65] = {0}; ///< Première ligne de blocs de chaque rangée de tuiles.
				int32 contextUpdateTileId = 0; ///< Tuile dont les probabilités sont gardées pour la suite.
				int32 tileSizeBytes = 4; ///< TileSizeBytes = tile_size_bytes_minus_1 + 1
				bool uniformTileSpacing = true; ///< Vrai si les tuiles sont réparties uniformément.
		};

		/**
		 * @struct NkAv1QuantParams
		 * @brief Les paramètres de quantification d'une trame.
		 * @ingroup MediaModule
		 */
		struct NkAv1QuantParams {
				int32 baseQIdx = 0; ///< Indice de quantification de base.
				int32 deltaQYDc = 0; ///< Écart du coefficient continu de luminance.
				int32 deltaQUDc = 0; ///< Écart du coefficient continu de U.
				int32 deltaQUAc = 0; ///< Écart des coefficients alternatifs de U.
				int32 deltaQVDc = 0; ///< Écart du coefficient continu de V.
				int32 deltaQVAc = 0; ///< Écart des coefficients alternatifs de V.
				bool usingQmatrix = false; ///< Vrai si les matrices de quantification sont employées.
				int32 qmY = 0, qmU = 0, qmV = 0; ///< Niveau de matrice pour Y, U et V.
		};

		/**
		 * @struct NkAv1SegmentationParams
		 * @brief Les paramètres de segmentation d'une trame (8 segments, 8 caractéristiques).
		 * @ingroup MediaModule
		 */
		struct NkAv1SegmentationParams {
				bool enabled = false; ///< Vrai si la segmentation est active.
				bool updateMap = false; ///< Vrai si la carte des segments est mise à jour.
				bool temporalUpdate = false; ///< Vrai si la mise à jour est temporelle.
				bool updateData = false; ///< Vrai si les données des segments sont mises à jour.
				bool featureEnabled[8][8] = {{false}}; ///< Fonctions activées par segment.
				int32 featureData[8][8] = {{0}}; ///< Valeur de chaque fonction par segment.
				int32 lastActiveSegId = 0; ///< Dernier segment actif.
				bool preSkipSegidPresent = false; ///< Vrai si l'identifiant de segment est lu avant le drapeau de saut.
		};

		/**
		 * @struct NkAv1LoopFilterParams
		 * @brief Les paramètres du filtre de déblocage : niveaux, netteté, deltas par référence et par mode.
		 * @ingroup MediaModule
		 */
		struct NkAv1LoopFilterParams {
				int32 level[4] = {0, 0, 0, 0}; ///< [0]=Y vert, [1]=Y horz, [2]=U, [3]=V
				int32 sharpness = 0; ///< Netteté du filtre de boucle.
				bool deltaEnabled = false; ///< Vrai si les écarts de force sont actifs.
				int32 refDeltas[8] = {1, 0, 0, 0, -1, 0, -1, -1}; ///< Écarts de force par image de référence.
				int32 modeDeltas[2] = {0, 0}; ///< Écarts de force par mode.
		};

		/**
		 * @struct NkAv1CdefParams
		 * @brief Les paramètres du filtre CDEF : amortissement et forces primaires et secondaires.
		 * @ingroup MediaModule
		 */
		struct NkAv1CdefParams {
				int32 dampingMinus3 = 0; ///< Amortissement CDEF, moins trois.
				int32 bits = 0; ///< cdef_bits
				int32 yPriStrength[8] = {0}; ///< Forces primaires de luminance.
				int32 ySecStrength[8] = {0}; ///< Forces secondaires de luminance.
				int32 uvPriStrength[8] = {0}; ///< Forces primaires de chrominance.
				int32 uvSecStrength[8] = {0}; ///< Forces secondaires de chrominance.
		};

		/**
		 * @struct NkAv1LrParams
		 * @brief Les paramètres de restauration de boucle, lus mais refusés au décodage s'ils sont actifs.
		 * @ingroup MediaModule
		 */
		struct NkAv1LrParams {
				int32 frameRestorationType[3] = {0, 0, 0}; ///< RESTORE_NONE=0
				int32 loopRestorationSize[3] = {0, 0, 0}; ///< Taille des unités de restauration par plan.
				bool usesLr = false; ///< Vrai si la restauration de boucle est employée.
		};

		// --- Frame header (§5.9) : keyframes intra + trames INTER (§5.9 complet). ---
		/**
		 * @struct NkAv1FrameHeader
		 * @brief L'en-tête de trame (§5.9), avec ses paramètres de quantification, de segmentation, de filtres et de
		 *        tuiles.
		 * @ingroup MediaModule
		 */
		struct NkAv1FrameHeader {
				/// @brief Vrai si l'en-tête demande seulement d'afficher une image déjà décodée.
				bool showExistingFrame = false;
				int32 frameToShow = 0; ///< Emplacement de cette image.
				bool frameIsIntra = true; ///< Vrai pour une image intra.

				int32 frameType = NK_Av1FrameType_Key_Frame; ///< Type de l'image.
				bool showFrame = true; ///< Vrai si l'image est affichée.
				bool showableFrame = false; ///< Vrai si elle pourra être affichée plus tard.
				bool errorResilientMode = false; ///< Mode résistant aux erreurs.
				bool disableCdfUpdate = false; ///< Vrai si l'adaptation des probabilités est coupée.
				int32 allowScreenContentTools = 0; ///< Autorise les outils pour les contenus d'écran.
				int32 forceIntegerMv = 0; ///< Force des vecteurs de mouvement entiers.
				int32 currentFrameId = 0; ///< Identifiant de l'image courante.
				bool frameSizeOverride = false; ///< Vrai si la taille de l'image est écrite dans l'en-tête.
				int32 orderHint = 0; ///< Indice d'ordre d'affichage.
				int32 primaryRefFrame = 7; ///< PRIMARY_REF_NONE = 7

				/// @brief Vrai si les probabilités ne sont pas mises à jour en fin d'image.
				bool disableFrameEndUpdateCdf = false;
				bool allowHighPrecisionMv = false; ///< Autorise la haute précision des vecteurs de mouvement.
				bool useRefFrameMvs = false; ///< Emploie les vecteurs de mouvement des références.
				bool allowIntrabc = false; ///< Autorise la copie de bloc intra.
				bool reducedTxSet = false; ///< Jeu de transformées réduit.

				int32 frameWidth = 0; ///< Largeur codée.
				int32 frameHeight = 0; ///< Hauteur.
				int32 upscaledWidth = 0; ///< Largeur après super-résolution.
				int32 renderWidth = 0; ///< Largeur de rendu.
				int32 renderHeight = 0; ///< Hauteur de rendu.
				int32 superresDenom = 8; ///< SUPERRES_NUM = 8 => pas d'upscale
				int32 miCols = 0; ///< Largeur en blocs de 4 x 4.
				int32 miRows = 0; ///< Hauteur en blocs de 4 x 4.

				int32 interpolationFilter = 0; ///< Filtre d'interpolation.
				bool isMotionModeSwitchable = false; ///< Vrai si le mode de mouvement se choisit par bloc.

				int32 refreshFrameFlags = 0; ///< Emplacements de référence rafraîchis (un bit par emplacement).
				int32 refFrameIdx[7] = {-1, -1, -1, -1, -1, -1, -1}; ///< Emplacement de chacune des sept références.

				// --- Champs inter (§5.9 chemins non-keyframe). Indices de trame de
				// référence : INTRA_FRAME=0, LAST=1..ALTREF=7 (NONE=-1). ---
				int32 orderHints[8] = {0}; ///< OrderHints[refFrame] (1..7)
				bool refFrameSignBias[8] = {false}; ///< Signe temporel de chaque référence.
				int32 gmType[8] = {0}; ///< GmType[ref] : 0=IDENTITY 1=TRANSLATION 2=ROTZOOM 3=AFFINE
				int32 gmParams[8][6] = {{0}}; ///< Paramètres de mouvement global de chaque référence.
				int32 skipModeFrame[2] = {0, 0}; ///< Références du mode de saut.

				bool codedLossless = false; ///< Vrai si toute l'image est codée sans perte.
				bool allLossless = false; ///< Vrai si elle reste sans perte après super-résolution.
				bool losslessArray[8] = {false}; ///< Sans perte par segment.

				int32 txMode = 0; ///< 0=ONLY_4X4, 1=LARGEST, 2=SELECT (TX_MODE_SELECT)
				int32 referenceSelect = 0; ///< Choix de référence simple ou composée par bloc.
				bool skipModePresent = false; ///< Vrai si le mode de saut est autorisé.
				bool reducedTxSetUsed = false; ///< Vrai si le jeu de transformées réduit est employé.
				bool allowWarpedMotion = false; ///< Autorise le mouvement déformé dans l'image.

				bool deltaQPresent = false; ///< Vrai si l'indice de quantification varie par super-bloc.
				int32 deltaQRes = 0; ///< Résolution de cette variation.
				bool deltaLfPresent = false; ///< Vrai si la force du filtre de boucle varie par super-bloc.
				int32 deltaLfRes = 0; ///< Résolution de cette variation.
				bool deltaLfMulti = false; ///< Vrai si la variation est distincte par direction et plan.

				NkAv1QuantParams quant; ///< Paramètres de quantification.
				NkAv1SegmentationParams seg; ///< Paramètres de segmentation.
				NkAv1LoopFilterParams lf; ///< Paramètres du filtre de boucle.
				NkAv1CdefParams cdef; ///< Paramètres du CDEF.
				NkAv1LrParams lr; ///< Paramètres de la restauration de boucle.
				NkAv1TileInfo tiles; ///< Découpage en tuiles.

				/// @brief Offset (octets, depuis le début de l'OBU de charge de trame) où commence
				/// la donnée des tiles (après le frame header). Rempli pour OBU_FRAME.
				usize headerEndByte = 0;
				bool valid = false; ///< Vrai si l'en-tête a été lu avec succès.
		};

		// Image décodée (I420 8-bit ; strides = largeurs de plan).
		/**
		 * @struct NkAv1Image
		 * @brief Une image décodée en I420 8 bits ; les pas valent les largeurs des plans.
		 * @ingroup MediaModule
		 */
		struct NkAv1Image {
				NkVector<nk_uint8> y, u, v; ///< Les plans Y, U et V.
				int32 width = 0, height = 0; ///< Taille en pixels.
				int32 yStride = 0, uvStride = 0; ///< Pas de ligne de la luminance et de la chrominance.
				int32 uvWidth = 0, uvHeight = 0; ///< Taille des plans de chrominance.
				int32 bitDepth = 8; ///< Bits par échantillon.
		};

		// Statistiques de parse (diagnostic : briques structurelles).
		/**
		 * @struct NkAv1ParseStats
		 * @brief Les statistiques de lecture, pour le diagnostic : OBU par type, tuiles, superblocs, feuilles de
		 *        partition, octets consommés, dépassement.
		 * @ingroup MediaModule
		 */
		struct NkAv1ParseStats {
				int32 obuCount = 0; ///< Unités lues.
				int32 tdCount = 0; ///< Délimiteurs temporels.
				int32 seqHdrCount = 0; ///< En-têtes de séquence.
				int32 frameHdrCount = 0; ///< En-têtes d'image.
				int32 tileGroupCount = 0; ///< Groupes de tuiles.
				int32 frameObuCount = 0; ///< Unités d'image complètes.
				int32 metadataCount = 0; ///< Unités de métadonnées.
				int32 paddingCount = 0; ///< Unités de bourrage.
				int32 tilesParsed = 0; ///< Tuiles analysées.
				int32 sbCount = 0;	  ///< superblocs parcourus
				int32 partLeaves = 0; ///< feuilles de partition
				usize bytesConsumed = 0; ///< Octets consommés.
				bool overran = false; ///< Vrai si la lecture a dépassé la fin des données.
		};

		// Emplacement (offset + taille) de la donnée compressée d'une tile dans la
		// charge du tile group (entrée du décodeur de symboles).
		/**
		 * @struct NkAv1TileEntry
		 * @brief La position et la taille de la donnée d'une tuile dans la charge de son groupe, avec son numéro, sa
		 *        rangée et sa colonne.
		 * @ingroup MediaModule
		 */
		struct NkAv1TileEntry {
				usize offset = 0; ///< offset (octets) dans la charge du tile group
				usize size = 0;	  ///< taille (octets) de la donnée de tile
				int32 tileNum = 0; ///< Indice de la tuile.
				int32 tileRow = 0; ///< Rangée de la tuile.
				int32 tileCol = 0; ///< Colonne de la tuile.
		};

		/**
		 * @struct NkAv1Decoder
		 * @brief Les fonctions statiques de lecture d'AV1 et le décodage d'une trame clé isolée ; pour un flux avec
		 *        trames inter, voir NkAv1StreamDecoder.
		 * @ingroup MediaModule
		 */
		struct NkAv1Decoder {
			public:
				// Parse un en-tête OBU (§5.3). `data`/`size` pointent sur le début d'un OBU.
				// Renvoie false si le buffer est trop court / réservé invalide. `out.payloadOffset`
				// et `out.payloadSize` délimitent la charge utile ; le prochain OBU commence à
				// `out.payloadOffset + out.payloadSize` (si hasSizeField ; sinon jusqu'à la fin).
				/**
				 * @fn ParseObuHeader
				 * @brief Lit l'en-tête d'un OBU (§5.3) ; l'OBU suivant commence à payloadOffset + payloadSize.
				 * @param data Le début de l'OBU.
				 * @param size Les octets disponibles.
				 * @param out L'en-tête ; sans champ de taille, la charge va jusqu'à la fin du tampon.
				 * @return false si le tampon est vide ou trop court pour l'extension, si le bit interdit vaut 1, si la
				 *         taille leb128 est illisible ou si la charge déborde du tampon.
				 */
				static bool ParseObuHeader(const uint8 *data, usize size, NkAv1ObuHeader &out);

				// Parcourt TOUS les OBU d'une "temporal unit" (une trame IVF), remplit les
				// statistiques et parse structurellement seq/frame headers. `seqOut` reçoit le
				// dernier sequence header vu (persistant pour le flux). Renvoie false si un OBU
				// déborde. Ne reconstruit AUCUN pixel (brique structurelle).
				/**
				 * @fn ParseTemporalUnit
				 * @brief Parcourt tous les OBU d'une unité temporelle (une trame IVF), compte-les et lit les en-têtes,
				 *        sans reconstruire de pixels.
				 * @param data L'unité temporelle.
				 * @param size Sa taille en octets.
				 * @param seqOut Le dernier en-tête de séquence vu ; à garder d'une unité à l'autre.
				 * @param frameOut Le dernier en-tête de trame lu.
				 * @param stats Les statistiques, cumulées.
				 * @return false si un OBU est illisible ou déborde (stats.overran passe alors à vrai).
				 */
				static bool ParseTemporalUnit(const uint8 *data, usize size, NkAv1SequenceHeader &seqOut,
											  NkAv1FrameHeader &frameOut, NkAv1ParseStats &stats);

				// Parse un Sequence Header OBU (§5.5). `data`/`size` = charge utile de l'OBU.
				/**
				 * @fn ParseSequenceHeader
				 * @brief Lit un en-tête de séquence (§5.5).
				 * @param data La charge utile de l'OBU.
				 * @param size Sa taille en octets.
				 * @param out L'en-tête lu.
				 * @return false si la lecture dépasse la charge.
				 */
				static bool ParseSequenceHeader(const uint8 *data, usize size, NkAv1SequenceHeader &out);

				// Parse le frame header (§5.9) contenu dans un OBU_FRAME ou OBU_FRAME_HEADER.
				// `seq` = sequence header courant. Remplit `out` (dont headerEndByte = offset,
				// en octets alignés, où débute la donnée de tiles pour un OBU_FRAME).
				/**
				 * @fn ParseFrameHeader
				 * @brief Lit l'en-tête d'une trame intra (clé ou intra-only), ou d'un « show existing », dans un
				 *        OBU_FRAME ou OBU_FRAME_HEADER.
				 * @param data La charge utile de l'OBU.
				 * @param size Sa taille en octets.
				 * @param seq L'en-tête de séquence courant.
				 * @param out L'en-tête lu ; headerEndByte donne où commencent les tuiles dans un OBU_FRAME.
				 * @return false si seq n'est pas valide, si la trame est inter, ou si la lecture déborde.
				 * @note Cette fonction statique s'arrête sur les trames inter ; NkAv1StreamDecoder lit leur en-tête
				 *       complet.
				 */
				static bool ParseFrameHeader(const uint8 *data, usize size, const NkAv1SequenceHeader &seq,
											 NkAv1FrameHeader &out);

				// Parse un tile_group_obu (§5.11.1) : lit tg_start/tg_end + les champs de
				// taille de tile (le(TileSizeBytes)), et remplit `tilesOut` avec l'offset et
				// la taille de CHAQUE tile dans la charge. `data`/`size` = charge du tile
				// group (pour un OBU_FRAME : payload + frameHeader.headerEndByte, taille
				// restante). Renvoie false si les tailles ne partitionnent pas EXACTEMENT la
				// charge. C'est la porte d'entrée du décodeur de symboles (une init_symbol
				// par tile). Vérifiable structurellement.
				/**
				 * @fn ParseTileGroup
				 * @brief Lit un groupe de tuiles (§5.11.1) : tg_start, tg_end et la position de chaque tuile dans la
				 *        charge, une init_symbol par tuile.
				 * @param data La charge du groupe (pour un OBU_FRAME : la charge à partir de headerEndByte).
				 * @param size Sa taille en octets.
				 * @param fh L'en-tête de la trame.
				 * @param tilesOut Les tuiles trouvées.
				 * @param tgStart La première tuile du groupe.
				 * @param tgEnd La dernière tuile du groupe.
				 * @return false si la trame n'a aucune tuile, si la lecture déborde, ou si les tailles ne partitionnent
				 *         pas exactement la charge.
				 */
				static bool ParseTileGroup(const uint8 *data, usize size, const NkAv1FrameHeader &fh,
										   NkVector<NkAv1TileEntry> &tilesOut, int32 &tgStart, int32 &tgEnd);

				// Décode une trame CLÉ intra en pixels (foundations : voir .cpp pour l'état réel
				// de bit-exactitude). `data`/`size` = OBU_FRAME (ou séquence complète d'OBU d'une
				// TU). Renvoie false si non supporté / erreur. Brique en cours.
				/**
				 * @fn DecodeKeyFrame
				 * @brief Décode en pixels une trame clé isolée, donnée par ses OBU (en-tête de séquence et OBU_FRAME).
				 * @param data Les OBU de l'unité temporelle.
				 * @param size Leur taille en octets.
				 * @param out L'image décodée.
				 * @param statsOut Si non nul, reçoit les statistiques de lecture.
				 * @return false s'il manque un en-tête de séquence ou un OBU_FRAME lisible, si la trame n'est pas une
				 *         trame clé, ou si le décodage échoue ou rencontre un outil refusé.
				 * @note « Brique en cours » (commentaire ci-dessus) est périmé au 24/12/2026 : les trames clés sont
				 *       décodées au bit près.
				 */
				static bool DecodeKeyFrame(const uint8 *data, usize size, NkAv1Image &out,
										   NkAv1ParseStats *statsOut = nullptr);

				/**
				 * @fn SelfTest
				 * @brief Vérifie leb128, FloorLog2, uvlc, su, ns, les invariants du décodeur de symboles et
				 *        l'adaptation des CDF, et les bornes de ReadLiteral.
				 * @return true si tout concorde.
				 */
				static bool SelfTest();
		};

		// =====================================================================
		// Décodeur de FLUX AV1 avec état persistant (DPB 8 slots, CDF sauvegardées,
		// champ de MV, order hints) : nécessaire pour les trames INTER. Une instance
		// par flux ; lui passer chaque temporal unit (une trame IVF) dans l'ordre.
		// Les images sorties sont en ORDRE D'AFFICHAGE (show_frame /
		// show_existing_frame gérés). From-scratch depuis la spec, comme le reste.
		// =====================================================================
		/**
		 * @class NkAv1StreamDecoder
		 * @brief Le décodeur d'un flux AV1 avec son état persistant (DPB de 8 emplacements, CDF sauvegardées, champ de
		 *        vecteurs, order hints), nécessaire aux trames inter.
		 * @ingroup MediaModule
		 * @note Une instance par flux ; lui passer les unités temporelles dans l'ordre. Les images sortent dans
		 *       l'ordre d'affichage (show_frame et show_existing_frame gérés). Non copiable.
		 */
		class NkAv1StreamDecoder {
			public:
				/// @brief Crée un décodeur de flux vide.
				NkAv1StreamDecoder();
				/// @brief Libère les images de référence.
				~NkAv1StreamDecoder();
				/// @brief Copie interdite.
				NkAv1StreamDecoder(const NkAv1StreamDecoder &) = delete;
				/// @brief Affectation par copie interdite.
				NkAv1StreamDecoder &operator=(const NkAv1StreamDecoder &) = delete;

				// Décode une temporal unit. Ajoute 0..n images (ordre d'affichage) à
				// outFrames. Renvoie false sur erreur ou feature non supportée (la
				// raison est disponible via LastError()).
				/**
				 * @fn DecodeTemporalUnit
				 * @brief Décode une unité temporelle et ajoute à outFrames les images à afficher (de 0 à n).
				 * @param data L'unité temporelle (une trame IVF).
				 * @param size Sa taille en octets.
				 * @param outFrames Les images, ajoutées en ordre d'affichage.
				 * @return false sur un OBU invalide, une trame avant l'en-tête de séquence, un en-tête invalide, un
				 *         « show existing » sur un emplacement vide, un en-tête de trame suivi de groupes de tuiles
				 *         séparés, ou un outil refusé ; LastError() en donne la raison.
				 */
				bool DecodeTemporalUnit(const uint8 *data, usize size, NkVector<NkAv1Image> &outFrames);

				// Message court (statique) décrivant la dernière erreur / le refus.
				/**
				 * @fn LastError
				 * @brief La raison du dernier échec, en texte court.
				 * @return Une chaîne statique ; vide s'il n'y a pas eu d'échec.
				 */
				const char *LastError() const;

			private:
				struct Impl;
				Impl *mImpl = nullptr;
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKAV1DECODER_H__
