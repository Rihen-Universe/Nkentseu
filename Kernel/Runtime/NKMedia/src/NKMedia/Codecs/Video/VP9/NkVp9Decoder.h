/**
 * @file NkVp9Decoder.h
 * @brief Le décodeur VP9 écrit sans libvpx : superframes, en-têtes non compressé et compressé, trames clés et
 *        intra-only, trames inter, filtre de boucle, adaptation des probabilités d'une trame à l'autre.
 * @ingroup MediaModule
 * @note D'après la « VP9 Bitstream & Decoding Process Specification » v0.7, réécrite (aucun code libvpx importé).
 *       L'ancien en-tête annonçait un chantier « brique 1 » (superframes et en-tête non compressé) ; c'est périmé au
 *       24/12/2026 : les briques 2 à 6 (en-tête compressé, contenu des trames clés, reconstruction intra, filtre de
 *       boucle, trames inter) sont dans NkVp9Decoder.cpp et NkVideoReader s'en sert. Limites relevées dans le code :
 *       les références doivent avoir la taille de la trame (pas de mise à l'échelle) ; DecodeInterFrame suppose les
 *       trois références à la même résolution.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKVP9DECODER_H__
#define __NKENTSEU_NKMEDIA_NKVP9DECODER_H__

#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace media {

		// Image décodée (I420 ; strides = largeurs des plans).
		/**
		 * @struct NkVp9Image
		 * @brief Une image décodée en I420 : trois plans, dont les pas valent les largeurs des plans.
		 * @ingroup MediaModule
		 */
		struct NkVp9Image {
				NkVector<nk_uint8> y, u, v; ///< Les plans Y, U et V.
				int32 width = 0, height = 0; ///< Taille en pixels.
				int32 yStride = 0, uvStride = 0; ///< Pas de ligne de la luminance et de la chrominance.
				int32 uvWidth = 0, uvHeight = 0; ///< Taille des plans de chrominance.
		};

		// Copie d'une NkVp9Image avec BORDURE ÉTENDUE (réplication des pixels de bord,
		// 96 px sur les 4 côtés, sur Y/U/V) : nécessaire pour la compensation de
		// mouvement (les MV clampés peuvent pointer légèrement hors image). `yOrigin`/
		// `uOrigin`/`vOrigin` pointent le pixel (0,0) logique ; lire à des offsets
		// négatifs (jusqu'à -96) ou au-delà de width/height (jusqu'à +96) est valide.
		/**
		 * @struct NkVp9RefBuffer
		 * @brief Une image de référence avec une bordure de 96 pixels répliqués sur les quatre côtés, pour la
		 *        compensation de mouvement.
		 * @ingroup MediaModule
		 * @note yOrigin, uOrigin et vOrigin pointent le pixel (0, 0) logique ; lire de -96 à +96 au-delà des bords
		 *       est valide.
		 */
		struct NkVp9RefBuffer {
				NkVector<nk_uint8> yBuf, uBuf, vBuf; ///< Les tampons des trois plans, bordures comprises.
				/// @brief Premier pixel utile de chaque plan.
				nk_uint8 *yOrigin = nullptr, *uOrigin = nullptr, *vOrigin = nullptr;
				int32 yStride = 0, uvStride = 0; ///< Pas de ligne.
				/// @brief Taille de la luminance et de la chrominance.
				int32 width = 0, height = 0, uvWidth = 0, uvHeight = 0;

				// Construit la bordure à partir d'une image décodée (BuildRefBuffer).
				/**
				 * @fn Build
				 * @brief Construit la copie bordée d'une image décodée.
				 * @param img L'image décodée.
				 * @param out La référence à remplir (tampons, origines, pas et tailles).
				 */
				static void Build(const NkVp9Image &img, NkVp9RefBuffer &out);
		};

		// --- Superframe VP9 : jusqu'à 8 trames concaténées + index final. ---
		// Le DERNIER octet 0b110xxxxx = marqueur : bits 0-2 = nb trames - 1,
		// bits 3-4 = taille des entrées - 1. L'index complet (même octet au début
		// ET à la fin) précède ce marqueur. Une charge sans marqueur = 1 trame.
		/**
		 * @struct NkVp9Superframe
		 * @brief Le découpage d'une superframe : jusqu'à 8 trames, avec leur position et leur taille dans la charge.
		 * @ingroup MediaModule
		 */
		struct NkVp9Superframe {
				static constexpr int32 kMaxFrames = 8; ///< Nombre maximal d'images dans une super-image.
				int32 count = 0; ///< nombre de trames (>= 1)
				usize offsets[kMaxFrames] = {0}; ///< Position de chaque image.
				usize sizes[kMaxFrames] = {0}; ///< Taille de chaque image.
		};

		// Types de trame (§7.2).
		/**
		 * @enum NkVp9FrameType
		 * @brief Le type d'une trame (§7.2) : clé ou non clé.
		 * @ingroup MediaModule
		 */
		enum NkVp9FrameType : nk_int32 { NK_Vp9FrameType_Key_Frame = 0, NK_Vp9FrameType_Non_Key_Frame = 1 };

		// Filtres d'interpolation (§6.2.5).
		/**
		 * @enum NkVp9InterpFilter
		 * @brief Le filtre d'interpolation de la compensation de mouvement (§6.2.5) ; NK_Vp9InterpFilter_Switchable le
		 * choisit par bloc.
		 * @ingroup MediaModule
		 */
		enum NkVp9InterpFilter : nk_int32 {
			NK_Vp9InterpFilter_Eight_Tap = 0, ///< Filtre à huit coefficients.
			NK_Vp9InterpFilter_Eight_Tap_Smooth = 1, ///< Filtre à huit coefficients, doux.
			NK_Vp9InterpFilter_Eight_Tap_Sharp = 2, ///< Filtre à huit coefficients, net.
			NK_Vp9InterpFilter_Bilinear = 3, ///< Filtre bilinéaire.
			NK_Vp9InterpFilter_Switchable = 4 ///< Filtre choisi bloc par bloc.
		};

		// En-tête de trame NON COMPRESSÉ (§6.2 uncompressed_header). Les champs non
		// présents dans le flux gardent leur valeur par défaut.
		/**
		 * @struct NkVp9FrameHeader
		 * @brief L'en-tête non compressé d'une trame (§6.2, uncompressed_header) ; un champ absent du flux garde sa
		 *        valeur par défaut.
		 * @ingroup MediaModule
		 */
		struct NkVp9FrameHeader {
				/// @brief Trame "show existing" : réaffiche une trame de référence, aucune donnée.
				bool showExistingFrame = false;
				int32 frameToShowMapIdx = 0; ///< Emplacement de l'image à réafficher.

				int32 profile = 0; ///< 0-3
				int32 frameType = NK_Vp9FrameType_Key_Frame; ///< Type de l'image (clé ou non).
				bool showFrame = false; ///< Vrai si l'image est affichée.
				bool errorResilient = false; ///< Mode résistant aux erreurs.
				bool intraOnly = false; ///< non-key sans référence inter (fond d'écran/refresh)

				/// @brief Color config (clé / intra-only).
				int32 bitDepth = 8;
				int32 colorSpace = 0; ///< 0=UNKNOWN,1=BT601,2=BT709,...,7=RGB
				bool colorRangeFull = false; ///< Vrai pour la pleine plage de valeurs.
				int32 subsamplingX = 1; ///< Sous-échantillonnage horizontal de la chrominance.
				int32 subsamplingY = 1; ///< Sous-échantillonnage vertical de la chrominance.

				/// @brief Dimensions.
				int32 width = 0;
				int32 height = 0; ///< Hauteur.
				int32 renderWidth = 0; ///< Largeur de rendu.
				int32 renderHeight = 0; ///< Hauteur de rendu.

				/// @brief Références (non-key).
				int32 resetFrameContext = 0;
				uint32 refreshFrameFlags = 0;	  ///< 8 bits : slots de référence rafraîchis
				int32 refFrameIdx[3] = {0, 0, 0}; ///< LAST/GOLDEN/ALTREF -> slot 0-7
				bool refFrameSignBias[3] = {false, false, false}; ///< Signe temporel de chaque référence.
				bool allowHighPrecisionMv = false; ///< Autorise la haute précision des vecteurs de mouvement.
				int32 interpFilter = NK_Vp9InterpFilter_Switchable; ///< Filtre d'interpolation.

				/// @brief Contexte/parallélisme.
				bool refreshFrameContext = false;
				/// @brief Vrai si les images peuvent être décodées en parallèle (pas d'adaptation).
				bool frameParallelDecoding = false;
				int32 frameContextIdx = 0; ///< Contexte de probabilités employé.

				/// @brief Filtre de boucle (§6.2.8). lfRefDeltas/lfModeDeltas PERSISTENT entre trames
				/// (voir ReadLoopFilter) : lfXxxDeltaUpdated indique quelles entrées viennent
				/// d'être relues CETTE trame ; les autres doivent être restaurées depuis l'état
				/// persistant (NkVp9EntropyState) par l'appelant, pas laissées au défaut struct.
				int32 lfLevel = 0;
				int32 lfSharpness = 0; ///< Netteté du filtre de boucle.
				bool lfDeltaEnabled = false; ///< Vrai si les écarts de force sont actifs.
				int32 lfRefDeltas[4] = {1, 0, -1, -1}; ///< Écarts de force par image de référence.
				int32 lfModeDeltas[2] = {0, 0}; ///< Écarts de force par mode.
				bool lfRefDeltaUpdated[4] = {false, false, false, false}; ///< Références dont l'écart est mis à jour.
				bool lfModeDeltaUpdated[2] = {false, false}; ///< Modes dont l'écart est mis à jour.

				/// @brief Quantification (§6.2.9).
				int32 baseQIdx = 0;
				int32 deltaQYDc = 0; ///< Écart du coefficient continu de luminance.
				int32 deltaQUvDc = 0; ///< Écart du coefficient continu de chrominance.
				int32 deltaQUvAc = 0; ///< Écart des coefficients alternatifs de chrominance.
				bool lossless = false; ///< Vrai pour une image codée sans perte.

				/// @brief Segmentation (§6.2.10).
				bool segEnabled = false;
				bool segUpdateMap = false; ///< Vrai si la carte des segments est mise à jour.
				bool segTemporalUpdate = false; ///< Vrai si la mise à jour est temporelle.
				uint8 segTreeProbs[7] = {255, 255, 255, 255, 255, 255, 255}; ///< Probabilités de l'arbre des segments.
				uint8 segPredProbs[3] = {255, 255, 255}; ///< Probabilités de la prédiction temporelle des segments.
				/// @brief segAbsDelta/segFeatureEnabled/segFeatureData ne sont RÉ-ÉCRITS par
				/// ReadSegmentation QUE si segUpdateData est vrai : sinon ils PERSISTENT
				/// depuis la trame précédente (setup_segmentation côté libvpx ne les touche
				/// pas du tout hors de ce cas) : DecodeKeyFrame/DecodeInterFrame restaurent
				/// ces 3 champs depuis NkVp9EntropyState quand segUpdateData est faux.
				bool segUpdateData = false;
				bool segAbsDelta = false; ///< Vrai si les valeurs de segment sont absolues et non relatives.
				bool segFeatureEnabled[8][4] = {{false}}; ///< Fonctions activées par segment.
				int32 segFeatureData[8][4] = {{0}}; ///< Valeur de chaque fonction par segment.

				/// @brief Tiles (§6.2.11).
				int32 tileColsLog2 = 0;
				int32 tileRowsLog2 = 0; ///< Logarithme en base 2 du nombre de rangées de tuiles.

				/// @brief Taille de l'en-tête compressé (octets) qui suit immédiatement.
				int32 headerSizeBytes = 0;
				/// @brief Offset (en octets, depuis le début de la trame) de l'en-tête compressé.
				int32 uncompressedBytes = 0;
		};

		// Modes de référence de trame (§7.4.12).
		/**
		 * @enum NkVp9ReferenceMode
		 * @brief Le mode de référence d'une trame (§7.4.12) : simple, composé, ou choisi par bloc.
		 * @ingroup MediaModule
		 */
		enum NkVp9ReferenceMode : nk_int32 {
			NK_Vp9ReferenceMode_Single_Reference = 0, ///< Une seule référence par bloc.
			NK_Vp9ReferenceMode_Compound_Reference = 1, ///< Deux références par bloc.
			NK_Vp9ReferenceMode_Select = 2 ///< Choix bloc par bloc.
		};

		// Composante de vecteur de mouvement (nmv_component).
		/**
		 * @struct NkVp9NmvComponent
		 * @brief Les probabilités d'une composante de vecteur de mouvement (nmv_component).
		 * @ingroup MediaModule
		 */
		struct NkVp9NmvComponent {
				uint8 sign = 128; ///< Probabilité du signe.
				uint8 classes[10] = {0}; ///< Probabilités des classes d'amplitude.
				uint8 class0[1] = {0}; ///< Probabilité de la classe zéro.
				uint8 bits[10] = {0}; ///< Probabilités des bits de l'amplitude entière.
				uint8 class0Fr[2][3] = {{0}}; ///< Probabilités de la fraction dans la classe zéro.
				uint8 fr[3] = {0}; ///< Probabilités de la fraction.
				uint8 class0Hp = 160; ///< Probabilité du bit de haute précision en classe zéro.
				uint8 hp = 128; ///< Probabilité du bit de haute précision.
		};

		// CONTEXTE D'ENTROPIE DE TRAME (FRAME_CONTEXT) : toutes les probabilités
		// adaptées, initialisées aux valeurs par défaut normatives (NkVp9Tables.inc)
		// puis mises à jour par l'en-tête compressé (diff update subexp).
		/**
		 * @struct NkVp9FrameContext
		 * @brief Le contexte d'entropie d'une trame (FRAME_CONTEXT) : toutes les probabilités adaptables.
		 * @ingroup MediaModule
		 * @note Initialisé aux valeurs normatives de NkVp9Tables.inc, puis mis à jour par l'en-tête compressé.
		 */
		struct NkVp9FrameContext {
				uint8 yModeProb[4][9]; ///< Probabilités des modes de luminance.
				uint8 uvModeProb[10][9]; ///< Probabilités des modes de chrominance.
				uint8 partitionProb[16][3]; ///< Probabilités des partitions.
				uint8 coefProbs[4][2][2][6][6][3]; ///< [txSize][plane][ref][bande][ctx][nœud]
				uint8 switchableInterpProb[4][2]; ///< Probabilités du choix du filtre d'interpolation.
				uint8 interModeProbs[7][3]; ///< Probabilités des modes inter.
				uint8 intraInterProb[4]; ///< Probabilités du choix intra ou inter.
				uint8 compInterProb[5]; ///< Probabilités du choix d'une référence composée.
				uint8 singleRefProb[5][2]; ///< Probabilités de la référence simple.
				uint8 compRefProb[5]; ///< Probabilités de la référence composée.
				uint8 txProbs32[2][3]; ///< Probabilités de la taille de transformée jusqu'à 32 x 32.
				uint8 txProbs16[2][2]; ///< Probabilités de la taille de transformée jusqu'à 16 x 16.
				uint8 txProbs8[2][1]; ///< Probabilités de la taille de transformée jusqu'à 8 x 8.
				uint8 skipProbs[3]; ///< Probabilités du saut de coefficients.
				uint8 nmvJoints[3]; ///< Probabilités de la nature du vecteur de mouvement.
				NkVp9NmvComponent nmvComps[2]; ///< Probabilités des deux composantes du vecteur.
		};

		// Compteurs (FRAME_COUNTS) accumulés PENDANT le décodage d'une trame
		// utilisés en fin de trame par l'adaptation "backward" des probabilités
		// (vp9_adapt_coef_probs/vp9_adapt_mode_probs/vp9_adapt_mv_probs, §8.4.1/2/3).
		// Remis à zéro (valeurs par défaut du struct) à chaque nouvelle trame.
		/**
		 * @struct NkVp9NmvComponentCounts
		 * @brief Les compteurs d'une composante de vecteur de mouvement, accumulés pendant le décodage d'une trame.
		 * @ingroup MediaModule
		 */
		struct NkVp9NmvComponentCounts {
				uint32 sign[2] = {0}; ///< Comptes du signe.
				uint32 classes[11] = {0}; ///< Comptes des classes.
				uint32 class0[2] = {0}; ///< Comptes de la classe zéro.
				uint32 bits[10][2] = {{0}}; ///< Comptes des bits d'amplitude.
				uint32 class0Fr[2][4] = {{0}}; ///< Comptes de la fraction en classe zéro.
				uint32 fr[4] = {0}; ///< Comptes de la fraction.
				uint32 class0Hp[2] = {0}; ///< Comptes du bit de haute précision en classe zéro.
				uint32 hp[2] = {0}; ///< Comptes du bit de haute précision.
		};

		/**
		 * @struct NkVp9FrameCounts
		 * @brief Les compteurs d'une trame (FRAME_COUNTS), qui servent en fin de trame à l'adaptation des probabilités
		 *        (§8.4.1 à 8.4.3) ; remis à zéro à chaque trame.
		 * @ingroup MediaModule
		 */
		struct NkVp9FrameCounts {
				uint32 yMode[4][10] = {{0}}; ///< Comptes des modes de luminance.
				uint32 uvMode[10][10] = {{0}}; ///< Comptes des modes de chrominance.
				uint32 partition[16][4] = {{0}}; ///< Comptes des partitions.
				uint32 coef[4][2][2][6][6][4] = {};	  ///< [tx][plane][ref][bande][ctx][token 0..3]
				uint32 eobBranch[4][2][2][6][6] = {}; ///< [tx][plane][ref][bande][ctx]
				uint32 switchableInterp[4][3] = {{0}}; ///< Comptes du filtre d'interpolation.
				uint32 interMode[7][4] = {{0}}; ///< Comptes des modes inter.
				uint32 intraInter[4][2] = {{0}}; ///< Comptes du choix intra ou inter.
				uint32 compInter[5][2] = {{0}}; ///< Comptes du choix composé.
				uint32 singleRef[5][2][2] = {}; ///< Comptes de la référence simple.
				uint32 compRef[5][2] = {{0}}; ///< Comptes de la référence composée.
				uint32 txP8x8[2][2] = {{0}}; ///< Comptes des transformées jusqu'à 8 x 8.
				uint32 txP16x16[2][3] = {{0}}; ///< Comptes des transformées jusqu'à 16 x 16.
				uint32 txP32x32[2][4] = {{0}}; ///< Comptes des transformées jusqu'à 32 x 32.
				uint32 skip[3][2] = {{0}}; ///< Comptes du saut de coefficients.
				uint32 mvJoints[4] = {0}; ///< Comptes de la nature du vecteur.
				NkVp9NmvComponentCounts mvComps[2]; ///< Comptes des deux composantes.
		};

		// État d'ENTROPIE PERSISTANT entre les trames d'un même flux (4 slots
		// FRAME_CONTEXT, §8.4). Le décodeur est composé de fonctions STATIQUES sans
		// état propre : c'est l'APPELANT qui possède cet état et le fait persister
		// d'une trame à l'autre (comme refImages/prevMvs) : construire une instance
		// une fois par flux (valeurs par défaut = non initialisé ; la 1re trame doit
		// être une trame clé, qui force un reset "past independence" complet).
		// DecodeKeyFrame/DecodeInterFrame gèrent SEULS le reset (clé/intra-only/
		// error-resilient) et l'adaptation backward de fin de trame ; ne JAMAIS
		// modifier ces champs depuis l'appelant.
		/**
		 * @struct NkVp9EntropyState
		 * @brief L'état d'entropie qui persiste d'une trame à l'autre d'un même flux : les quatre contextes, la carte
		 *        de segmentation, les données de segments et les deltas du filtre de boucle.
		 * @ingroup MediaModule
		 * @note L'appelant en construit une instance par flux et la garde d'un appel à l'autre, sans en modifier les
		 *       champs : DecodeKeyFrame et DecodeInterFrame font seuls la remise à zéro et l'adaptation. La première
		 *       trame doit être une trame clé.
		 */
		struct NkVp9EntropyState {
				/// @brief Les quatre contextes de probabilités gardés d'une image à l'autre.
				NkVp9FrameContext frameContexts[4];
				bool lastFrameWasKey = false; ///< Vrai si l'image précédente était une image clé.
				/// @brief Carte de SEGMENTATION persistante (segment_id par unité mi 8x8, taille
				/// miRows*miCols de la DERNIÈRE trame décodée avec segEnabled) : utilisée pour
				/// la prédiction temporelle (read_inter_segment_id). Vide = indisponible (→ 0
				/// pour toute prédiction). Mise à jour par DecodeKeyFrame/DecodeInterFrame
				/// UNIQUEMENT si la trame décodée avait segEnabled (sinon inchangée, comme
				/// vp9_swap_current_and_last_seg_map côté libvpx).
				NkVector<uint8> lastFrameSegMap;
				/// @brief Données de features de segmentation (quantizer/loop-filter/ref/skip par
				/// segment) : PERSISTANTES entre trames tant que segUpdateData reste faux
				/// (voir NkVp9FrameHeader::segUpdateData). Reset par SetupPastIndependence.
				bool segAbsDelta = false;
				/// @brief Fonctions de segment actives, gardées d'une image à l'autre.
				bool segFeatureEnabled[8][4] = {{false}};
				int32 segFeatureData[8][4] = {{0}}; ///< Valeurs de segment gardées d'une image à l'autre.
				/// @brief Deltas de loop filter (§6.2.8) : PERSISTANTS entre trames (voir
				/// NkVp9FrameHeader::lfRefDeltaUpdated/lfModeDeltaUpdated). Reset par
				/// SetupPastIndependence (mêmes valeurs par défaut que set_default_lf_deltas).
				int32 lfRefDeltas[4] = {1, 0, -1, -1};
				int32 lfModeDeltas[2] = {0, 0}; ///< Écarts de force par mode, gardés d'une image à l'autre.
		};

		// Résultat du parse de l'en-tête compressé.
		/**
		 * @struct NkVp9CompressedHeader
		 * @brief Ce que l'en-tête compressé apporte en plus des probabilités : le mode de transformée et le mode de
		 *        référence.
		 * @ingroup MediaModule
		 */
		struct NkVp9CompressedHeader {
				int32 txMode = 0;		 ///< 0..4 (4 = TX_MODE_SELECT)
				int32 referenceMode = 0; ///< NkVp9ReferenceMode
		};

		/**
		 * @struct NkVp9Decoder
		 * @brief Le décodeur VP9 : des fonctions statiques sans état ; l'état du flux est un NkVp9EntropyState tenu
		 *        par l'appelant.
		 * @ingroup MediaModule
		 */
		struct NkVp9Decoder {
			public:
				// Découpe une charge utile (trame WebM/IVF) en trames VP9 individuelles
				// via l'index de superframe (§Annexe B). Sans index : 1 trame = tout.
				/**
				 * @fn ParseSuperframe
				 * @brief Découpe une charge utile (bloc WebM ou IVF) en trames VP9 grâce à l'index de superframe
				 *        (annexe B) ; sans index, la charge entière est une trame.
				 * @param data La charge utile.
				 * @param size Sa taille en octets.
				 * @param out Le découpage (count est remis à 0 au départ).
				 * @return false si data est nul, si size vaut 0 ou si l'index déborde de la charge ; true sinon.
				 */
				static bool ParseSuperframe(const uint8 *data, usize size, NkVp9Superframe &out);

				// Parse l'en-tête NON COMPRESSÉ d'une trame (§6.2). Renvoie false si le
				// flux est invalide (marqueur/sync code/profil non gérés).
				// `refW/refH` : dimensions à utiliser quand la taille est HÉRITÉE d'une
				// trame de référence (flag par réf) : le décodeur complet passera celles
				// du slot référencé ; 0 = inconnu → width/height = sentinelle négative et
				// tile_info/headerSize ne sont pas fiables.
				/**
				 * @fn ParseUncompressedHeader
				 * @brief Lit l'en-tête non compressé d'une trame (§6.2).
				 * @param data Le début de la trame.
				 * @param size Sa taille en octets.
				 * @param out L'en-tête lu.
				 * @param refW La largeur à prendre quand la taille est héritée d'une référence ; 0 si elle est
				 *        inconnue (width et height reçoivent alors une valeur négative et les champs des tuiles et de
				 *        headerSizeBytes ne sont pas fiables).
				 * @param refH La hauteur, dans le même cas.
				 * @return false si le marqueur de trame, le profil, le code de synchronisation ou la configuration de
				 *         couleur est invalide, ou si la lecture déborde.
				 */
				static bool ParseUncompressedHeader(const uint8 *data, usize size, NkVp9FrameHeader &out,
													int32 refW = 0, int32 refH = 0);

				// Initialise le contexte aux probabilités par défaut normatives.
				/**
				 * @fn InitDefaultFrameContext
				 * @brief Remplit un contexte avec les probabilités par défaut normatives.
				 * @param fc Le contexte à remplir.
				 */
				static void InitDefaultFrameContext(NkVp9FrameContext &fc);

				// Parse l'EN-TÊTE COMPRESSÉ (§6.3, read_compressed_header) : bool decoder
				// (identique VP8 : ⚠ mais VP9 lit UN BIT MARQUEUR à l'init, qui doit
				// valoir 0) + mises à jour de probabilités (diff update : flag proba 252
				// puis delta subexp remappé via inv_map_table). `data` pointe sur les
				// `size` octets de l'en-tête compressé (après l'en-tête non compressé).
				// Renvoie false si marqueur invalide ou débordement du bool decoder.
				/**
				 * @fn ParseCompressedHeader
				 * @brief Lit l'en-tête compressé (§6.3) et applique ses mises à jour de probabilités au contexte.
				 * @param data Le début de l'en-tête compressé, juste après l'en-tête non compressé.
				 * @param size Sa taille en octets (headerSizeBytes).
				 * @param hdr L'en-tête non compressé de la même trame.
				 * @param fc Le contexte, mis à jour sur place.
				 * @param out Le mode de transformée et le mode de référence lus.
				 * @return false si data est nul, si size vaut 0, si le bit marqueur du décodeur booléen vaut 1 ou si
				 *         la lecture dépasse la fin de plus de 2 octets.
				 * @note Le décodeur booléen est celui de VP8 ; VP9 lit en plus un bit marqueur nul à l'amorçage.
				 */
				static bool ParseCompressedHeader(const uint8 *data, usize size, const NkVp9FrameHeader &hdr,
												  NkVp9FrameContext &fc, NkVp9CompressedHeader &out);

				// Statistiques du parse de contenu (brique 3 : consommation, pas encore
				// de reconstruction).
				/**
				 * @struct NkTileParseStats
				 * @brief Les statistiques de lecture du contenu d'une trame : tuiles, blocs, blocs sans résidu,
				 *        coefficients lus et pire dépassement du décodeur booléen.
				 */
				struct NkTileParseStats {
						int32 tiles = 0;	   ///< tiles décodées
						int32 blocks = 0;	   ///< blocs feuilles (unités de prédiction)
						int32 skipBlocks = 0;  ///< blocs à skip=1 (aucun résidu)
						int64 eobTotal = 0;	   ///< somme des EOB (nb de coefficients lus)
						int32 maxOverread = 0; ///< pire dépassement bool decoder (≤2 = normal)
				};

				// BRIQUE 3 : parse le CONTENU d'une trame CLÉ (§8-9), tiles (tailles 4
				// octets BE sauf la dernière) → partitions récursives 64→4 (arbre +
				// contextes above/left) → modes intra kf (arbres à voisins) + tx_size/
				// skip/segment → TOKENS résiduels (decode_coefs : bandes, contexte des
				// voisins du scan, modèle de Pareto, catégories d'extra bits). Les
				// coefficients sont décodés puis JETÉS (reconstruction = brique 4).
				// `tileData` = début des données de tiles (après en-têtes non compressé
				// + compressé) ; `chdr` = résultat de ParseCompressedHeader (tx_mode).
				// Renvoie false si une tile ne se consomme pas EXACTEMENT.
				/**
				 * @fn ParseKeyFrameContent
				 * @brief Lit le contenu d'une trame clé ou intra-only (tuiles, partitions, modes, coefficients) sans
				 *        reconstruire l'image : sert à valider la consommation du flux.
				 * @param tileData Le début des données de tuiles, après les deux en-têtes.
				 * @param tileSize Leur taille en octets.
				 * @param hdr L'en-tête non compressé.
				 * @param fc Le contexte d'entropie de la trame.
				 * @param chdr Le résultat de ParseCompressedHeader.
				 * @param stats Les statistiques de lecture (remises à zéro au départ).
				 * @return false si les données sont vides, si la taille de l'image est inconnue, si la trame n'est ni
				 * clé ni intra-only, ou si une tuile ne se consomme pas exactement.
				 */
				static bool ParseKeyFrameContent(const uint8 *tileData, usize tileSize, const NkVp9FrameHeader &hdr,
												 const NkVp9FrameContext &fc, const NkVp9CompressedHeader &chdr,
												 NkTileParseStats &stats);

				// BRIQUE 4 : décode ENTIÈREMENT une trame clé/intra-only (en-têtes +
				// contenu + prédiction intra + déquantification + transformées
				// inverses) → image I420. `frame` = une trame VP9 (déjà extraite de
				// son superframe). Sans loop filter pour l'instant (brique 5).
				// `entropy` : état d'adaptation persistant du FLUX (NkVp9EntropyState),
				// géré ENTIÈREMENT ici (reset past-independence + adaptation backward
				// de fin de trame) : l'appelant le fait juste persister d'un appel à
				// l'autre, comme refImages/prevMvs.
				/**
				 * @fn DecodeKeyFrame
				 * @brief Décode entièrement une trame clé ou intra-only en image I420 : en-têtes, prédiction intra,
				 *        déquantification, transformées inverses, filtre de boucle, adaptation des probabilités.
				 * @param frame Une trame VP9, déjà extraite de sa superframe.
				 * @param size Sa taille en octets.
				 * @param out L'image décodée.
				 * @param entropy L'état d'entropie du flux, remis à zéro puis adapté ici.
				 * @param statsOut Si non nul, reçoit les statistiques de lecture.
				 * @param applyLoopFilter false pour sauter le filtre de boucle.
				 * @return false si l'en-tête est invalide, si la trame est un « show existing » ou une trame inter, si
				 *         les en-têtes dépassent la trame, ou si le contenu ne se décode pas.
				 * @note L'ancien commentaire « sans loop filter pour l'instant » est périmé : le filtre est appliqué
				 *       quand applyLoopFilter est vrai.
				 */
				static bool DecodeKeyFrame(const uint8 *frame, usize size, NkVp9Image &out, NkVp9EntropyState &entropy,
										   NkTileParseStats *statsOut = nullptr, bool applyLoopFilter = true);

				// BRIQUE 6 : décode une trame INTER (non-clé, non-intra-only) référençant
				// jusqu'à 3 images déjà décodées. `refImages[i]` : LAST(0)/GOLDEN(1)/
				// ALTREF(2) : l'appelant résout `hdr.refFrameIdx` en amont (slots 0-7) ;
				// le sign bias est lu directement dans l'en-tête (`refFrameSignBias`),
				// pas besoin de le fournir. Limites documentées : références de MÊME
				// taille uniquement (pas de mise à l'échelle) ; `usePrevFrameMvs` doit
				// être `false` si la trame précédente n'est pas éligible (clé, intra-
				// only, error-resilient, taille différente : § use_prev_frame_mvs de
				// dec_api). `prevMvs` : grille MV/ref de la trame précédente
				// (miRows*miCols), ignorée si `usePrevFrameMvs` est faux. `outMvGrid` :
				// si non nul, redimensionné à miRows*miCols et rempli avec la grille
				// MV/ref de CETTE trame (pour servir de `prevMvs` à la trame SUIVANTE,
				// si elle est éligible).
				/**
				 * @fn DecodeInterFrame
				 * @brief Décode une trame inter (ni clé, ni intra-only) qui s'appuie sur trois images déjà décodées.
				 * @param frame Une trame VP9, déjà extraite de sa superframe.
				 * @param size Sa taille en octets.
				 * @param refImages Les références LAST (0), GOLDEN (1) et ALTREF (2), déjà résolues par l'appelant
				 *        à partir de hdr.refFrameIdx ; elles doivent avoir la taille de la trame.
				 * @param out L'image décodée.
				 * @param entropy L'état d'entropie du flux, adapté ici.
				 * @param statsOut Si non nul, reçoit les statistiques de lecture.
				 * @param applyLoopFilter false pour sauter le filtre de boucle.
				 * @param usePrevFrameMvs true seulement si la trame précédente est éligible (ni clé, ni intra-only, ni
				 *        error-resilient, même taille).
				 * @param prevMvs La grille de vecteurs de la trame précédente (miRows x miCols), ignorée si
				 *        usePrevFrameMvs est faux.
				 * @param outMvGrid Si non nul, redimensionné à miRows x miCols et rempli avec la grille de cette trame,
				 *        à passer en prevMvs à la suivante.
				 * @return false si l'en-tête est invalide, si la trame est clé, intra-only ou « show existing », si la
				 *         taille héritée n'est pas résolue, si les en-têtes dépassent la trame, si une référence manque
				 *         ou n'a pas la taille de la trame, ou si le contenu ne se décode pas.
				 */
				static bool DecodeInterFrame(const uint8 *frame, usize size, const NkVp9Image *refImages[3],
											 NkVp9Image &out, NkVp9EntropyState &entropy,
											 NkTileParseStats *statsOut = nullptr, bool applyLoopFilter = true,
											 bool usePrevFrameMvs = false, const struct NkVp9MvRef *prevMvs = nullptr,
											 NkVector<struct NkVp9MvRef> *outMvGrid = nullptr);

				/**
				 * @fn SelfTest
				 * @brief Vérifie le découpage d'une superframe synthétique, d'une charge sans index et la lecture d'un
				 *        en-tête de trame clé forgé (64x48).
				 * @return true si les trois cas donnent les valeurs attendues.
				 */
				static bool SelfTest();
		};

		// Grille MV + réf sauvegardée après décodage d'une trame (pour use_prev_frame_mvs
		// de la trame SUIVANTE). Une entrée par unité 8x8 (mi).
		/**
		 * @struct NkVp9MvRef
		 * @brief Les vecteurs et les références d'une unité 8x8 d'une trame décodée, gardés pour la trame suivante
		 *        (use_prev_frame_mvs).
		 * @ingroup MediaModule
		 */
		struct NkVp9MvRef {
				int8 refFrame[2] = {-1, -1}; ///< -1 = NONE ; 0=INTRA (non stocké, cf note)
				int16 mvRow[2] = {0, 0}; ///< Composante verticale de chacun des deux vecteurs.
				int16 mvCol[2] = {0, 0}; ///< Composante horizontale de chacun des deux vecteurs.
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKVP9DECODER_H__
