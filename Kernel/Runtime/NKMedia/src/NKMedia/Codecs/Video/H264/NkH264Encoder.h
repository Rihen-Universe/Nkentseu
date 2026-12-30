// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkH264Encoder.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief L'encodeur H.264 de base (ISO/IEC 14496-10), écrit sans ffmpeg : flux Annex-B (.h264, .264) ou MP4 et
 *        MOV, décodable par ffmpeg, VLC et les navigateurs.
 * @ingroup MediaModule
 * @note Chaîne par trame : RGB, YCbCr 4:2:0, macroblocs intra (16x16 et 4x4) ou inter (P_L0_16x16, P_Skip),
 *       transformée entière 4x4 et Hadamard du DC, quantification, CAVLC, NAL ; reconstruction cohérente au bit
 *       près avec le décodeur, déblocage en boucle, tranches encodées en parallèle. Algorithmes réécrits à la sauce
 *       Nkentseu (références lues : norme H.264, minih264 de lieff).
 *       Périmé au 24/12/2026 : l'ancien en-tête parlait d'une « brique 2b » toute IDR avec la chroma sans résidu
 *       (« le résidu chroma arrive en brique 2c/3 ») ; les images P et le résidu de chroma sont faits.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKH264ENCODER_H__
#define __NKENTSEU_NKMEDIA_NKH264ENCODER_H__

#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKMedia/Video/NkVideoTypes.h" // NkVideoInputFormat
#include "NKMedia/Codecs/Video/H264/NkH264BitWriter.h"
#include "NKMedia/Video/Containers/NkMp4H264Writer.h"
#include "NKFileSystem/NkFile.h"

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkH264Encoder
		 * @brief L'encodeur H.264 : ouvrir un fichier, écrire des trames, fermer ; pistes audio et sous-titres en
		 *        MP4 et MOV.
		 * @ingroup MediaModule
		 */
		struct NkH264Encoder {
			public:
				// Ouvre `path` (.h264/.264 élémentaire Annex-B). `qp` 0..51 (petit = meilleure qualité).
				// `gop` = intervalle entre images IDR (les autres sont des P inter-frame). gop=1 → tout IDR.
				/**
				 * @fn Open
				 * @brief Ouvre un fichier de sortie : MP4 si le chemin finit par .mp4 ou .mov, sinon flux élémentaire
				 *        Annex-B.
				 * @param path Le chemin du fichier.
				 * @param width La largeur en pixels.
				 * @param height La hauteur en pixels.
				 * @param fpsNum Le numérateur de la cadence.
				 * @param fpsDen Le dénominateur de la cadence.
				 * @param qp Le paramètre de quantification, borné à 0..51 (petit : meilleure qualité).
				 * @param gop L'intervalle entre images IDR, les autres étant des P ; 1 (ou moins) donne tout en IDR.
				 * @return false si une dimension ou la cadence est <= 0, si une allocation échoue ou si le fichier
				 *         ne s'ouvre pas.
				 * @note Vérifié au 24/12/2026 : path n'est pas testé contre nullptr, et un second Open sans Close
				 *       n'est pas refusé (les tampons du premier fuient). Constat non corrigé.
				 */
				bool Open(const char *path, int32 width, int32 height, int32 fpsNum = 25, int32 fpsDen = 1,
						  int32 qp = 26, int32 gop = 30);

				// Encode une trame (pixels haut-en-bas) comme image IDR (I-slice) et l'écrit.
				/**
				 * @fn WriteFrame
				 * @brief Encode une trame (lignes de haut en bas) et l'écrit, en IDR ou en P selon le GOP.
				 * @param pixels Les pixels de la trame.
				 * @param fmt Le format des pixels.
				 * @return false si l'encodeur n'est pas ouvert ou si pixels est nul.
				 * @note Périmé au 24/12/2026 : le commentaire ci-dessus dit « comme image IDR » ; les trames hors
				 *       IDR sont des P.
				 */
				bool WriteFrame(const uint8 *pixels, NkVideoInputFormat fmt);

				// (23/10) La prochaine trame encodee sera une image IDR (le direct en veut une toutes les 2 s).
				/**
				 * @fn ForceKeyFrame
				 * @brief Force une image IDR à la prochaine trame (le direct en veut une toutes les 2 s).
				 */
				void ForceKeyFrame() {
					mForceIdr = true;
				}

				/**
				 * @fn Close
				 * @brief Termine le fichier et libère les tampons.
				 * @return false si l'encodeur n'était pas ouvert.
				 */
				bool Close();

				/**
				 * @fn IsOpen
				 * @brief Dit si l'encodeur est ouvert.
				 * @return true entre Open et Close.
				 */
				bool IsOpen() const {
					return mOpen;
				}

				/**
				 * @fn FrameCount
				 * @brief Le nombre de trames encodées.
				 * @return Le compteur de trames.
				 */
				int32 FrameCount() const {
					return mFrame;
				}

				// Pistes audio PCM (mode .mp4/.mov) : LPCM 16 bits. Plusieurs pistes = choix de langue.
				// `lang3` = code ISO-639-2 (ex "fre","eng") ou nullptr. Renvoie l'index de piste.
				/**
				 * @fn AddAudioTrack
				 * @brief Ajoute une piste audio LPCM 16 bits (MP4 et MOV seulement) ; plusieurs pistes donnent le
				 *        choix de la langue.
				 * @param sampleRate La fréquence d'échantillonnage.
				 * @param channels Le nombre de canaux.
				 * @param lang3 Le code ISO 639-2 (par exemple "fre", "eng"), ou nullptr.
				 * @return L'indice de la piste ; -1 hors MP4.
				 */
				int32 AddAudioTrack(int32 sampleRate, int32 channels, const char *lang3 = nullptr);
				/**
				 * @fn WriteAudioPcm
				 * @brief Ajoute des échantillons entrelacés à une piste audio ; sans effet hors MP4.
				 * @param trackIdx L'indice de la piste.
				 * @param interleaved Les échantillons entrelacés.
				 * @param frames Le nombre de trames audio.
				 */
				void WriteAudioPcm(int32 trackIdx, const int16 *interleaved, uint32 frames);
				// Pistes sous-titres (tx3g) : plusieurs = choix de langue.
				/**
				 * @fn AddSubtitleTrack
				 * @brief Ajoute une piste de sous-titres tx3g (MP4 et MOV seulement).
				 * @param lang3 Le code ISO 639-2, ou nullptr.
				 * @return L'indice de la piste ; -1 hors MP4.
				 */
				int32 AddSubtitleTrack(const char *lang3 = nullptr);
				/**
				 * @fn AddSubtitle
				 * @brief Ajoute un sous-titre à une piste ; sans effet hors MP4.
				 * @param trackIdx L'indice de la piste.
				 * @param utf8 Le texte en UTF-8.
				 * @param startMs Le début en millisecondes.
				 * @param durMs La durée en millisecondes.
				 */
				void AddSubtitle(int32 trackIdx, const char *utf8, uint32 startMs, uint32 durMs);

				// Debug/validation : dumpe la reconstruction (YUV420 planar, recadrée) de chaque trame
				// dans `path`, pour comparaison bit-à-bit avec la sortie d'un décodeur de référence.
				/**
				 * @fn EnableReconDump
				 * @brief Écrit la reconstruction de chaque trame (YUV 4:2:0 planaire, recadré) dans un fichier, pour
				 *        la comparer au bit près à un décodeur de référence.
				 * @param path Le chemin du fichier.
				 * @return true si le fichier est ouvert.
				 */
				bool EnableReconDump(const char *path);

				// Auto-test : encode un dégradé en mémoire, vérifie que le flux commence par SPS/PPS/IDR
				// et que le round-trip prédiction+résidu reconstruit l'image à un PSNR élevé.
				/**
				 * @fn SelfTest
				 * @brief Encode un dégradé en mémoire, vérifie que le flux commence par SPS, PPS et IDR, et que la
				 *        reconstruction atteint un PSNR élevé.
				 * @return true si le test passe.
				 */
				static bool SelfTest();

				// (23/10) OU PART LE TEMPS : des chronos par phase, cumules sur toutes les trames, poses
				// seulement si EnableProfile(true) (sinon aucun appel d'horloge). Lus par NKMediaTest --mesure-h264.
				/**
				 * @struct Profile
				 * @brief Où part le temps : des chronos par phase, cumulés sur toutes les trames, posés seulement
				 *        si EnableProfile(true) (sinon aucun appel d'horloge). Lus par NKMediaTest --mesure-h264.
				 */
				struct Profile {
						float64 conversionMs = 0.0; ///< RGB -> YUV
						float64 intraMs = 0.0;		///< macroblocs des images IDR
						float64 skipMs = 0.0;		///< essais P_Skip (TryInterSkip)
						float64 motionMs = 0.0;		///< recherche de mouvement (entiere + demi + quart)
						float64 residualMs = 0.0;	///< P code : compensation, residu, CAVLC, reconstruction
						float64 deblockingMs = 0.0; ///< filtre de deblocage
						float64 plansMs = 0.0;		///< plans demi-pel de la reference (une fois par image P)
						float64 totalIMs = 0.0, totalPMs = 0.0;
						int32 imagesI = 0, imagesP = 0;
						int64 mbSkipped = 0, mbCodes = 0;
						int64 integerPositions = 0; ///< positions entieres evaluees par la recherche
				};

				/**
				 * @fn EnableProfile
				 * @brief Active ou coupe la mesure du temps par phase.
				 * @param oui true pour mesurer.
				 */
				void EnableProfile(bool oui) {
					mProfileActive = oui;
				}

				/**
				 * @fn ReadProfile
				 * @brief Les temps cumulés par phase.
				 * @return Le profil mesuré.
				 */
				const Profile &ReadProfile() const {
					return mProfile;
				}

				/**
				 * @brief (23/10) La recherche de mouvement exhaustive à +-16 d'avant (1 089 positions par macrobloc) :
				 *        la référence de qualité des bancs. Faux (le défaut) : la recherche rapide, qui tient le temps
				 *        réel.
				 */
				bool exhaustiveSearch = false;
				/**
				 * @brief Contre-épreuve h264-recherche-zero : la recherche rapide n'essaie que le vecteur nul (la
				 *        taille du flux explose).
				 */
				bool mutationZeroSearch = false;
				/**
				 * @brief (23/10) Tranches par image, encodées en parallèle (une par cœur) : 0 = automatique (8 au
				 *        plus, 4 rangées de macroblocs au moins chacune), 1 = une seule tranche (le flux d'avant, au
				 *        bit près).
				 */
				int32 slices = 0;
				/**
				 * @brief Contre-épreuve h264-plans-arrondi : le plan « j » (centre demi-pel) arrondi d'une unité de
				 *        trop ; la reconstruction de l'encodeur s'écarte alors de celle d'un décodeur standard.
				 */
				bool mutationRoundedPlanes = false;

			private:
				Profile mProfile;
				bool mProfileActive = false;
				float64 ProfileNowMs() const;
				Profile &CurrentProfile(); ///< (23/10) celui de la tranche de ce fil, sinon le commun
				int32 EffectiveSlices() const;
				void WriteSliceHeader(NkH264BitWriter &bs, int32 premierMb, bool idr);
				void EncodeSliceP(int32 r0, int32 r1, NkVector<uint8> &nal);
				void EncodeSliceI(int32 r0, int32 r1, NkVector<uint8> &nal);
				NkFile mFile;
				NkMp4H264Writer mMp4Writer; // muxer MP4 si le chemin est .mp4/.mov
				bool mMp4 = false;
				int32 mWidth = 0, mHeight = 0;
				int32 mMbW = 0, mMbH = 0;
				int32 mLumaW = 0, mLumaH = 0, mChromaW = 0, mChromaH = 0;
				int32 mFpsNum = 25, mFpsDen = 1;
				int32 mQp = 26;
				int32 mFrame = 0;
				bool mOpen = false;
				bool mDeblock = true; // filtre de déblocage en boucle actif
				NkFile mReconFile;	  // dump de reconstruction (validation)
				bool mReconDump = false;

				// Plans source (padding au multiple de 16 luma / 8 chroma).
				uint8 *mY = nullptr, *mCb = nullptr, *mCr = nullptr;
				// Reconstruction de la trame (référence de prédiction intra des voisins).
				uint8 *mRecY = nullptr, *mRecCb = nullptr, *mRecCr = nullptr;
				// Référence inter : reconstruction déblocquée de la trame précédente (P-slices).
				uint8 *mRefY = nullptr, *mRefCb = nullptr, *mRefCr = nullptr;
				// Par macrobloc : vecteur mouvement (quart-pel) + indicateur inter (P), pour la prédiction de MV.
				int32 *mMvX = nullptr, *mMvY = nullptr, *mMbInter = nullptr;
				int32 mGop = 30, mFrameNum = 0, mPoc = 0;
				int32 mSinceIdr = 0;	///< (23/10) trames depuis la derniere IDR
				bool mForceIdr = false; ///< (23/10) la prochaine trame sera une IDR
				// total_coeff des blocs luma 4×4 (contexte nC CAVLC), grille (mMbW*4) × (mMbH*4).
				int32 *mLumaNz = nullptr;
				// idem chroma par composante (Cb,Cr), grille (mMbW*2) × (mMbH*2).
				int32 *mChromaNz[2] = {nullptr, nullptr};
				// mode Intra_4×4 de chaque bloc luma 4×4 (2=DC par défaut / pour non-I4×4), pour la
				// prédiction du mode des voisins. Grille (mMbW*4) × (mMbH*4).
				int32 *mI4Mode = nullptr;

				void ConvertToYuv(const uint8 *pixels, NkVideoInputFormat fmt);
				void EncodeFrame(NkVector<uint8> &out);

				// État chroma d'un macrobloc (niveaux + CBP), partagé entre I_16×16 et I_4×4.
				struct ChromaMb {
						int32 lvl[2][4][16]; // niveaux quantifiés (AC en positions 1..15) par composante/bloc
						int32 dcLvl[2][4];	 // niveaux DC chroma (Hadamard 2×2 + quant)
						int32 cbp;			 // 0=aucun, 1=DC, 2=DC+AC
				};

				void EncodeMacroblock(NkH264BitWriter &bs, int32 mbX, int32 mbY); // I_16×16
				void EncodeMbIntra4x4(NkH264BitWriter &bs, int32 mbX, int32 mbY); // I_4×4
				// P-slices (inter-frame) : trame P complète, macrobloc P_L0_16×16, détection P_Skip.
				void EncodePFrame(NkVector<uint8> &out);
				bool TryInterSkip(int32 mbX, int32 mbY);					   // vrai + commit si le MB est P_Skip
				void EncodeMbInter(NkH264BitWriter &bs, int32 mbX, int32 mbY); // P_L0_16×16 codé
				// Compensation de mouvement depuis la référence (quart-pel luma / 1-8-pel chroma bilinéaire).
				void McLuma(int32 px, int32 py, int32 mvx, int32 mvy, uint8 out[256]);
				// (23/10) LES PLANS DEMI-PEL DE LA REFERENCE, calcules une fois par image P : la compensation et la
				// recherche y LISENT au lieu de refiltrer chaque pixel (jusqu'a 36 lectures bornees pour un « j »).
				// Memes valeurs, au bit pres, que McLumaBounded (la formule de la norme, lecture bornee).
				void McLumaBounded(int32 px, int32 py, int32 mvx, int32 mvy, uint8 out[256]);
				bool McLumaPlans(int32 px, int32 py, int32 mvx, int32 mvy, uint8 out[256]) const; // faux : hors plans
				void PreparePlanes();
				int32 FastSearch(int32 mbX, int32 mbY, int32 pmx, int32 pmy, int32 &bix,
								 int32 &biy);			  // rend les positions vues
				static constexpr int32 kPlaneMargin = 32; ///< pixels de reference hors image couverts par les plans
				uint8 *mPlanF = nullptr, *mPlanB = nullptr, *mPlanH = nullptr, *mPlanJ = nullptr; ///< plein, b, h, j
				int16 *mPlanHor = nullptr; ///< le filtre horizontal brut (avant arrondi), source de « j »
				int32 mPlanPas = 0, mPlaneLines = 0;
				bool mPlanesReady = false;
				int32 *mMvPrecX = nullptr, *mMvPrecY = nullptr; ///< les vecteurs de l'image P precedente
				void McChroma(int32 comp, int32 cpx, int32 cpy, int32 mvx, int32 mvy, uint8 out[64]);
				void PredictMv(int32 mbX, int32 mbY, int32 &pmx, int32 &pmy); // prédicteur médian (MVD)
				void SkipMv(int32 mbX, int32 mbY, int32 &smx, int32 &smy);	  // prédicteur P_Skip
				// Prédit (intra DC) + résidu + reconstruit le chroma (DC 2×2 + AC), remplit `c`.
				void ComputeChroma(int32 mbX, int32 mbY, bool availTop, bool availLeft, ChromaMb &c);
				// Résidu + reconstruction chroma à partir d'une prédiction donnée (intra DC ou compensée).
				void ComputeChromaFromPred(int32 mbX, int32 mbY, const uint8 pred[2][64], ChromaMb &c);
				// Écrit le résidu chroma (DC puis AC) en CAVLC + met à jour la grille nC chroma.
				void WriteChromaResidual(NkH264BitWriter &bs, int32 mbX, int32 mbY, const ChromaMb &c);
				// Filtre de déblocage en boucle (§8.7) appliqué à la reconstruction (luma + chroma).
				void DeblockFrame();
				void Free();
		};

	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKH264ENCODER_H__
