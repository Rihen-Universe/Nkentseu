/**
 * @file NkVideoReader.cpp
 * @brief implémentation (AVI/MJPEG d'abord).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKMedia/Video/NkVideoReader.h"
#include "NKMedia/Video/NkVideoWriter.h" // SelfTest

#include "NKImage/Core/NkImage.h"
#include "NKImage/Codecs/JPEG/NkJPEGCodec.h"
#include "NKMedia/Codecs/Video/H264/NkH264Decoder.h"
#include "NKMedia/Codecs/Video/H264/NkH264Encoder.h" // (10/12/2026) SelfTestH264 : l'aller-retour
#include "NKMedia/Codecs/Video/VP8/NkVp8Decoder.h"
#include "NKMedia/Codecs/Video/VP9/NkVp9Decoder.h"
#include "NKMedia/Codecs/Video/HEVC/NkHevcDecoder.h"
#include "NKMedia/Codecs/Video/Mpeg2/NkMpeg2Decoder.h"
#include "NKMedia/Codecs/Video/Theora/NkTheoraDecoder.h"
#include "NKMedia/Codecs/Video/AV1/NkAv1Decoder.h"
#include "NKFileSystem/NkFile.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKMemory/NKMemory.h"
#include "NKCore/NkAtomic.h"
#include "NKThreading/NkThreadPool.h"

// (30/12/2026) <cstring> et <new> retirés : la comparaison des chemins passe par NkString::Compare, et le new de
// placement vient de NKMemory/NKMemory.h (NkAllocator.h).
#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__) || defined(_M_IX86)
#include <emmintrin.h> // _mm_pause (attente active courte du parallel-for local)
#define NK_VIDEOREADER_X86_PAUSE 1
#endif

namespace nkentseu {
	namespace media {

#include "NKMedia/Video/NkVideoReaderHelpers.inl" // aides internes : parallélisme, MPEG-2, Ogg, EBML/WebM, flux de transport

		struct NkVideoReader::Impl {
				NkBackend backend = NkBackend::NK_Backend_None;
				NkCodec codec = NkCodec::NK_Codec_None;
				NkVector<nk_uint8> bytes;	 // fichier complet (AVI/MOV)
				NkVector<NkFrameRef> frames; // table des images (offset dans `bytes`)
				NkVector<NkString> seqPaths; // séquence : chemins des images triés
				NkVideoReaderInfo info;
				int32 cursor = 0;
				int32 bitCount = 24;				 // NK_Codec_Raw_RGB
				NkVector<nk_uint8> h264Sps, h264Pps; // H264 : SPS/PPS extraits de l'avcC
				int32 nalLenSize = 4;				 // taille du préfixe de longueur AVCC
				NkVector<bool> h264Keyframe;		 // parallèle à `frames` : image clé (IDR) en ordre de décodage
				NkVector<NkH264Frame> h264Dpb;		 // RefPicList0 : [0] = frame la plus récente (multi-réf)
				int32 h264PrevIndex = -2;			 // index de la dernière frame décodée (séquentialité)
				// Réordonnancement POC (les B se décodent dans le désordre → réaffichage par POC).
				// Clé de tri = POC GLOBAL monotone : gopBase (grand pas par IDR) + poc. Ainsi le POC
				// min du buffer est TOUJOURS la prochaine image à afficher, sans flush explicite.
				int32 lastPoc = 0;					// POC de la dernière frame décodée (rempli par Decode)
				bool lastIsIdr = false;				// la dernière frame décodée est un IDR (rempli par Decode)
				int32 h264DecodeCursor = 0;			// prochain sample H264 à décoder (ordre bitstream)
				int64 h264GopBase = 0;				// décalage de POC par GOP (incrémenté à chaque IDR)
				int32 h264ReorderMax = 4;			// taille du buffer de réordonnancement (num B max)
				int32 h264OutCount = 0;				// nombre d'images sorties (ordre d'affichage)
				NkVector<NkVideoFrame> h264Reorder; // frames RGBA décodées, en attente d'affichage
				NkVector<nk_int64> h264ReorderKey;	// POC global parallèle

				// ── VP8 ─────────────────────────────────────────────────────────────
				// Pas de B-frames en VP8 : ordre de décodage == ordre d'affichage, le
				// curseur générique suffit. MAIS certains blocs sont des images altref
				// INVISIBLES (`show_frame == 0`) : décodées (elles mettent à jour les
				// références) mais jamais affichées. `vp8DisplayBlocks[i]` = indice du bloc
				// qui produit la i-ème image AFFICHÉE ; Decode(i) décode tous les blocs
				// depuis le précédent affiché (altref intermédiaires comprises).
				NkVp8DecoderState vp8State;
				NkVector<nk_int32> vp8DisplayBlocks;
				NkVector<bool> vp8Keyframe; // parallèle à vp8DisplayBlocks (image clé ?)
				int32 vp8PrevIndex = -2;	// dernier index AFFICHÉ décodé (séquentialité)

				// ── VP9 ─────────────────────────────────────────────────────────────
				// Contrairement à VP8/H264, un bloc conteneur (bloc EBML SimpleBlock ou
				// trame IVF) peut contenir une SUPERFRAME VP9 (jusqu'à 8 sous-trames
				// concaténées, cf. Annexe B) : `frames[]` reste la table des blocs bruts,
				// mais l'unité de décodage VP9 est la SOUS-TRAME — `vp9Units[]` (une
				// entrée par sous-trame, en ordre de décodage) et `vp9DisplayUnits[]`
				// (indices dans vp9Units des sous-trames AFFICHÉES — show_frame OU
				// show_existing_frame —, en ordre d'affichage) sont donc distincts de
				// `frames`/`vp8DisplayBlocks`. Les champs d'en-tête utiles au décodage
				// (refFrameIdx/refreshFrameFlags/dims/errorResilient) sont mis en cache
				// à l'analyse (Vp9ScanUnits) pour ne jamais re-parser l'en-tête pendant
				// Decode(). Pas de réordonnancement d'affichage (comme VP8, contrairement
				// à H264) : ordre d'affichage = sous-suite monotone de l'ordre de décodage.
				struct Vp9Unit {
						int32 blockIdx = -1;			  // index dans `frames`
						usize subOffset = 0, subSize = 0; // sous-région DANS ce bloc
						bool showFrame = false;
						bool showExistingFrame = false;
						int32 frameToShowMapIdx = 0;
						bool isKeyOrIntraOnly = false;
						bool errorResilient = false;
						int32 refFrameIdx[3] = {0, 0, 0};
						uint32 refreshFrameFlags = 0;
						int32 width = 0, height = 0;
						// (14/12/2026, unkeny-video, V1) La couleur de la sous-trame : celle de son en-tête
						// pour une image clé ou intra-only (color_config), sinon celle de la dernière d'avant.
						int32 colorSpace = 0;
						bool colorRangeFull = false;
				};

				NkVector<Vp9Unit> vp9Units;
				NkVector<nk_int32> vp9DisplayUnits;
				NkVp9EntropyState vp9Entropy; // état persistant (frame_contexts + segmentation)
				NkVp9Image vp9RefSlots[8];	  // DPB VP9 : 8 slots explicites (refresh_frame_flags)
				bool vp9SlotValid[8] = {false, false, false, false, false, false, false, false};
				int32 vp9PrevIndex = -2;		  // dernier index AFFICHÉ décodé (séquentialité)
				bool vp9PrevEligibleBase = false; // use_prev_frame_mvs : trame précédente non clé/intra
				int32 vp9PrevWidth = 0, vp9PrevHeight = 0;
				NkVector<NkVp9MvRef> vp9MvGrid; // grille MV de la dernière trame (use_prev_frame_mvs)

				// ── HEVC/H.265 ───────────────────────────────────────────────────────
				// Le décodeur HEVC ne stocke AUCUN DPB (comme aucun de nos décodeurs) :
				// c'est le reader qui résout POC→pointeur d'image avant chaque appel. Les B
				// (bi-prédiction) imposent un réordonnancement décodage→affichage EXACT, ici
				// piloté par une clé d'affichage GLOBALE monotone précalculée par image
				// (`hevcGlobalKey[]` = gopBase par IDR + POC) : le POC min restant à décoder
				// borne quand on peut sortir la plus petite clé du buffer (pas d'heuristique
				// « profondeur B », cf. `hevcSuffixMinKey[]`). SPS/PPS/POC/type de slice sont
				// tous PRÉCALCULÉS à l'ouverture (HevcBuildPocTables) — Decode() n'a plus
				// qu'à résoudre les références dans `hevcDpb` et déquantifier/reconstruire.
				NkHevcSps hevcSps;
				NkHevcPps hevcPps;
				bool hevcHaveSps = false, hevcHavePps = false;
				int32 hevcNalLenSize = 4;			 // longueur préfixe NALU (MP4/MKV) ; 0 = Annex-B
				NkVector<nk_int32> hevcPoc;			 // POC intra-GOP par image (ordre décodage) — clé DPB
				NkVector<nk_int64> hevcGlobalKey;	 // clé d'affichage globale monotone (tri réordo)
				NkVector<nk_int64> hevcSuffixMinKey; // min(hevcGlobalKey[i..fin]) — borne de sortie exacte
				NkVector<bool> hevcIsIdr;			 // image IDR (vide le DPB, POC repart à 0)
				NkVector<bool> hevcKeyframe;		 // IRAP (IDR/BLA/CRA) — point de resynchro SeekFrame
				NkVector<NkHevcFrame> hevcDpb;		 // DPB : images de référence décodées (résolues par POC)
				int32 hevcDecodeCursor = 0;			 // prochaine image à décoder (ordre bitstream)
				int32 hevcOutCount = 0;				 // images sorties (ordre d'affichage)
				NkVector<NkVideoFrame> hevcReorder;	 // RGBA décodées en attente d'affichage
				NkVector<nk_int64> hevcReorderKey;	 // clé d'affichage globale parallèle

				// ── Décodage-anticipé HEVC ──────────────────────────────────────────
				// UN décodage d'avance lancé en tâche de fond quand ReadFrame RETOURNE
				// une image : le décodage de l'image suivante (ordre bitstream)
				// chevauche le travail de l'appelant (conversion/affichage).
				// DÉTERMINISTE ET BIT-EXACT : c'est EXACTEMENT le décodage qui aurait
				// eu lieu au prochain ReadFrame (mêmes entrées, même DPB) — seule
				// l'heure d'exécution change. La tâche a l'EXCLUSIVITÉ de Impl entre
				// deux appels de l'API (l'appelant re-synchronise via
				// HevcPrefetchWait avant tout autre accès : ReadFrame/Seek/dtor).
				bool hevcPrefetchPending = false; // tâche en vol (à récolter)
				NkAtomic<int32> hevcPrefetchDone; // 1 = terminé (publie ok+frame)
				bool hevcPrefetchOk = false;
				int32 hevcPrefetchIdx = -1;
				NkVideoFrame hevcPrefetchFrame;

				void HevcPrefetchWait() {
					if (!hevcPrefetchPending)
						return;
					while (hevcPrefetchDone.Load() == 0)
						ReaderCpuRelax();
				}

				Impl() = default;

				~Impl() {
					HevcPrefetchWait(); // la tâche référence cet Impl : la joindre AVANT destruction
					Av1DestroyDecoder();
				}

				// ── MPEG-2 (ES .m2v ou piste vidéo TS stream_type 0x02) ─────────────
				// NkMpeg2Decoder::DecodeAll consomme le flux élémentaire ENTIER et rend
				// les images DÉJÀ réordonnancées (DPB + recul des B gérés par le
				// décodeur) : le reader décode tout à l'ouverture et garde les plans
				// YUV — Decode(index) n'est plus qu'une conversion RGBA, le curseur
				// générique (ReadFrame/SeekFrame/CurrentIndex) suffit, et le seek est
				// O(1) (pas de redécodage depuis le dernier I/GOP).
				NkVector<NkMpeg2Frame> mpeg2Frames; // toutes les images (ordre d'AFFICHAGE)

				// ── Theora (Ogg .ogv) ───────────────────────────────────────────────
				// Le décodeur consomme le conteneur Ogg ENTIER (Open + DecodeNextFrame
				// séquentiel ; pas de B en Theora : ordre décodage == ordre affichage
				// -> curseur générique). Retour arrière (SeekFrame) : ré-Open (reset
				// complet golden/previous) puis redécodage en avant depuis le début en
				// jetant les images intermédiaires (l'API ne repart pas d'une image
				// arbitraire). La piste audio (Vorbis) est ignorée par le décodeur
				// (il ne suit que le flux logique Theora).
				NkTheoraDecoder theoraDec;
				int32 theoraNextIndex = 0; // prochaine image que DecodeNextFrame produira

				// ── AV1 ───────────────────────────────────────────────────────────────────
				// Contrairement à VP8/VP9 (DPB géré ICI), TOUT l'état persistant AV1
				// (DPB 8 slots, CDF sauvegardées, champ de MV, order hints) vit dans
				// `NkAv1StreamDecoder` : le reader lui passe chaque temporal unit
				// (une trame IVF / un bloc WebM / un sample MP4) dans l'ordre et reçoit
				// 0..n images DÉJÀ en ordre d'affichage (show_frame/show_existing_frame
				// gérés, altref invisibles décodées mais non sorties). Le mapping
				// affichage->TU est précalculé STRUCTURELLEMENT à l'ouverture
				// (Av1ScanTus, sans décoder de pixels) : `av1DisplayTu[i]` = TU qui
				// produit la i-ème image affichée, `av1Keyframe[i]` = point d'accès
				// aléatoire (TU débutant par une KEY affichée). Seek = reset COMPLET
				// du StreamDecoder (destroy+recreate) + rejeu des OBUs de config
				// hors-bande (av1C, WebM/MP4) + redécodage depuis la clé précédente.
				NkAv1StreamDecoder *av1Dec = nullptr; // reset = destroy + recreate (non copiable)
				NkVector<nk_uint8> av1ConfigObus;	  // OBUs de l'av1C (seq header hors-bande), rejoués après reset
				NkVector<nk_int32> av1DisplayTu;	  // index d'affichage -> index de TU dans `frames`
				NkVector<bool> av1Keyframe;			  // parallèle : point d'accès aléatoire ?
				NkVector<NkAv1Image> av1Pending;	  // images sorties par la dernière TU, pas encore consommées
				uint64 av1PendingPos = 0;			  // curseur dans av1Pending
				int32 av1OutBase = 0;				  // index d'affichage de av1Pending[av1PendingPos]
				int32 av1NextTu = 0;				  // prochaine TU à passer au StreamDecoder
				int32 av1PrevIndex = -2;			  // dernier index AFFICHÉ décodé (séquentialité)

				void Av1DestroyDecoder() {
					if (av1Dec) {
						av1Dec->~NkAv1StreamDecoder();
						memory::NkFree(av1Dec);
						av1Dec = nullptr;
					}
				}

				// (Re)crée le décodeur de flux (état vierge) et rejoue les OBUs de
				// config hors-bande (av1C) — une TU sans trame est valide et pose le
				// sequence header dans l'état du décodeur.
				bool Av1ResetDecoder() {
					Av1DestroyDecoder();
					av1Dec = (NkAv1StreamDecoder *)memory::NkAlloc(sizeof(NkAv1StreamDecoder));
					if (!av1Dec)
						return false;
					new (av1Dec) NkAv1StreamDecoder();
					av1Pending.Clear();
					av1PendingPos = 0;
					if (av1ConfigObus.Size() > 0) {
						NkVector<NkAv1Image> none;
						if (!av1Dec->DecodeTemporalUnit(av1ConfigObus.Data(), (usize)av1ConfigObus.Size(), none))
							return false;
					}
					return true;
				}

				// Marche les OBU d'un buffer (en-tête + LEB128, §5.3) SANS décoder de
				// pixels : met à jour le sequence header persistant et, si demandé,
				// compte les trames AFFICHÉES (show_frame OU show_existing_frame) et
				// détecte le point d'accès aléatoire (1er OBU de trame = KEY affichée).
				// Sert au scan des TU ET au parse des OBUs de config av1C.
				// ⚠️ On ne passe PAS par NkAv1Decoder::ParseFrameHeader ici : le parse
				// structurel complet d'un en-tête INTER peut échouer sans l'état DPB
				// (frame_size_with_refs…). Les 4 premiers bits de l'uncompressed_header
				// (§5.9.2) suffisent au scan et ne dépendent d'aucun état :
				//   show_existing_frame f(1) [ + frame_to_show, ignoré ]
				//   frame_type f(2), show_frame f(1)
				// (cas reduced_still_picture_header : KEY affichée, zéro bit à lire).
				static bool Av1WalkObus(const uint8 *d, usize n, NkAv1SequenceHeader &seq, bool &haveSeq,
										int32 *shownCount, bool *randomAccess) {
					usize pos = 0;
					bool seenFrame = false;
					while (pos < n) {
						NkAv1ObuHeader oh;
						if (!NkAv1Decoder::ParseObuHeader(d + pos, n - pos, oh))
							return false;
						const uint8 *payload = d + pos + oh.payloadOffset;
						const usize plen = oh.payloadSize;
						if (oh.type == NK_Av1ObuType_Sequence_Header) {
							NkAv1SequenceHeader s;
							if (NkAv1Decoder::ParseSequenceHeader(payload, plen, s)) {
								seq = s;
								haveSeq = true;
							}
						} else if (oh.type == NK_Av1ObuType_Frame || oh.type == NK_Av1ObuType_Frame_Header) {
							if (!haveSeq)
								return false; // trame avant tout sequence header (in-band OU av1C)
							bool showExisting = false, showFr = false;
							int32 ftype = NK_Av1FrameType_Key_Frame;
							if (seq.reducedStillPictureHeader) {
								showFr = true; // frame_type = KEY, show_frame = 1 (implicites)
							} else {
								if (plen < 1)
									return false;
								const uint8 b0 = payload[0]; // bits MSB->LSB
								showExisting = ((b0 >> 7) & 1) != 0;
								if (!showExisting) {
									ftype = (int32)((b0 >> 5) & 3);
									showFr = ((b0 >> 4) & 1) != 0;
								}
							}
							if (showExisting) {
								if (shownCount)
									++(*shownCount);
							} else {
								if (!seenFrame && randomAccess)
									*randomAccess = (ftype == NK_Av1FrameType_Key_Frame && showFr);
								seenFrame = true;
								if (showFr && shownCount)
									++(*shownCount);
							}
						}
						pos += oh.payloadOffset + plen;
					}
					return true;
				}

				// Scan structurel des TU (`frames[]`) : construit le mapping
				// affichage->TU + les points d'accès aléatoire. Le nombre de trames
				// affichées peut différer du nombre de TU (trames cachées altref,
				// show_existing_frame). `av1ConfigObus` est parcouru d'abord (seq
				// header hors-bande WebM/MP4 ; vide pour IVF, seq en bande).
				bool Av1ScanTus() {
					NkAv1SequenceHeader seq;
					bool haveSeq = false;
					if (av1ConfigObus.Size() > 0 &&
						!Av1WalkObus(av1ConfigObus.Data(), (usize)av1ConfigObus.Size(), seq, haveSeq, nullptr, nullptr))
						return false;
					av1DisplayTu.Clear();
					av1Keyframe.Clear();
					for (uint64 t = 0; t < frames.Size(); ++t) {
						int32 shown = 0;
						bool ra = false;
						if (!Av1WalkObus(bytes.Data() + frames[t].offset, frames[t].size, seq, haveSeq, &shown, &ra))
							return false;
						for (int32 s = 0; s < shown; ++s) {
							av1DisplayTu.PushBack((int32)t);
							av1Keyframe.PushBack(ra && s == 0);
						}
					}
					return av1DisplayTu.Size() > 0;
				}

				const NkHevcFrame *HevcFindByPoc(int32 poc) const {
					for (uint64 k = 0; k < hevcDpb.Size(); ++k)
						if (hevcDpb[k].poc == poc)
							return &hevcDpb[k];
					return nullptr;
				}

				// Dimensions d'AFFICHAGE = pic_width/height - fenêtre de conformance
				// (×SubWidthC/SubHeightC, §7.4.3.2.1 ; 4:2:0 -> ×2 sur les deux axes).
				void HevcSetDimsFromSps() {
					const int32 subW = (hevcSps.chromaFormatIdc == 1 || hevcSps.chromaFormatIdc == 2) ? 2 : 1;
					const int32 subH = (hevcSps.chromaFormatIdc == 1) ? 2 : 1;
					info.width = hevcSps.width - subW * (hevcSps.confWinLeft + hevcSps.confWinRight);
					info.height = hevcSps.height - subH * (hevcSps.confWinTop + hevcSps.confWinBottom);
				}

				// Parse un HEVCDecoderConfigurationRecord (mêmes octets pour la boîte `hvcC`
				// ISOBMFF ET le `CodecPrivate` EBML V_MPEGH/ISO/HEVC) : lengthSizeMinusOne +
				// tableaux de NAL (VPS/SPS/PPS) regroupés par type. On n'extrait QUE les
				// structures SPS/PPS (le décodeur les prend en paramètre — pas besoin de
				// reconstruire un Annex-B ; le VPS n'est pas consommé par le décodeur).
				void ParseHvcCBytes(const uint8 *p, usize n) {
					if (n < 23)
						return;
					hevcNalLenSize = (p[21] & 3) + 1;
					const int32 numArrays = p[22];
					usize pos = 23;
					for (int32 a = 0; a < numArrays && pos + 3 <= n; ++a) {
						const int32 nalType = p[pos] & 0x3F;
						const int32 numNalus = ((int32)p[pos + 1] << 8) | p[pos + 2];
						pos += 3;
						for (int32 u = 0; u < numNalus && pos + 2 <= n; ++u) {
							const int32 len = ((int32)p[pos] << 8) | p[pos + 1];
							pos += 2;
							if (pos + (usize)len > n)
								return;
							if (nalType == 33) {
								NkHevcSps s;
								if (NkHevcDecoder::ParseSps(p + pos, (usize)len, s)) {
									hevcSps = s;
									hevcHaveSps = true;
								}
							} else if (nalType == 34) {
								NkHevcPps pp;
								if (NkHevcDecoder::ParsePps(p + pos, (usize)len, pp)) {
									hevcPps = pp;
									hevcHavePps = true;
								}
							}
							pos += (usize)len;
						}
					}
				}

				// Précalcule, image par image en ORDRE DE DÉCODAGE (sur `frames[]` = NAL de
				// slice VCL, un par image), le POC réel (§8.3.1, prevPocTid0 mis à jour
				// seulement par les images TemporalId==0 non-RASL/RADL/sous-couche-non-ref) et
				// une clé d'affichage GLOBALE monotone (gopBase incrémenté à chaque IDR + POC),
				// puis le min suffixe des clés (borne de sortie du réordonnancement). SPS/PPS
				// doivent déjà être résolus (`hevcSps`/`hevcPps`). Un en-tête de slice qui ne
				// parse pas (cas non géré) fait échouer l'ouverture proprement.
				bool HevcBuildPocTables() {
					const uint64 nf = frames.Size();
					if (nf == 0 || !hevcHaveSps || !hevcHavePps)
						return false;
					hevcPoc.Resize(nf);
					hevcGlobalKey.Resize(nf);
					hevcSuffixMinKey.Resize(nf);
					hevcIsIdr.Resize(nf);
					hevcKeyframe.Resize(nf);
					int32 prevPocTid0 = 0;
					int64 gopBase = 0;
					bool first = true;
					for (uint64 i = 0; i < nf; ++i) {
						const uint8 *nd = bytes.Data() + frames[i].offset;
						const usize nsz = frames[i].size;
						const int32 nalType = (nd[0] >> 1) & 0x3F;
						const int32 temporalId = (nd[1] & 0x7) - 1;
						NkHevcSliceHeader sh;
						if (!NkHevcDecoder::ParseSliceHeader(nd, nsz, hevcSps, hevcPps, sh))
							return false;
						const bool isIdr = (nalType == NK_HevcNalType_Idr_W_Radl || nalType == NK_HevcNalType_Idr_N_Lp);
						const bool isIrap = (nalType >= 16 && nalType <= 23);
						const int32 poc =
							NkHevcDecoder::ComputePoc(sh.picOrderCntLsb, hevcSps.log2MaxPocLsb, isIdr, prevPocTid0);
						if (isIdr && !first)
							gopBase += 1000000; // nouvelle clé de GOP : le GOP suivant s'affiche APRÈS
						hevcPoc[i] = poc;
						hevcIsIdr[i] = isIdr;
						hevcKeyframe[i] = isIrap;
						hevcGlobalKey[i] = gopBase + (int64)poc;
						const bool subNonRef = (nalType == NK_HevcNalType_Trail_N || nalType == NK_HevcNalType_Tsa_N ||
												nalType == NK_HevcNalType_Stsa_N || nalType == NK_HevcNalType_Radl_N ||
												nalType == NK_HevcNalType_Rasl_N);
						const bool raslRadl = (nalType == NK_HevcNalType_Radl_N || nalType == NK_HevcNalType_Radl_R ||
											   nalType == NK_HevcNalType_Rasl_N || nalType == NK_HevcNalType_Rasl_R);
						if (temporalId == 0 && !subNonRef && !raslRadl)
							prevPocTid0 = poc;
						first = false;
					}
					int64 mn = 0x7FFFFFFFFFFFFFFFLL;
					for (uint64 j = nf; j-- > 0;) {
						if (hevcGlobalKey[j] < mn)
							mn = hevcGlobalKey[j];
						hevcSuffixMinKey[j] = mn;
					}
					return true;
				}

				// Remplace `frames[]` (une entrée par ÉCHANTILLON MP4/MKV = access unit, NALU
				// longueur-préfixées) par une entrée par NAL de SLICE VCL (la 1re de chaque
				// échantillon), pointant DIRECTEMENT sur l'en-tête NAL dans `bytes` : le
				// décodeur prend ce NAL tel quel (pas de reconstruction Annex-B nécessaire —
				// il reçoit SPS/PPS en paramètre). Récupère aussi SPS/PPS en bande (hev1) si
				// le hvcC ne les portait pas. Retourne false si aucune slice trouvée.
				bool HevcSliceNalsFromSamples() {
					NkVector<NkFrameRef> out;
					for (uint64 i = 0; i < frames.Size(); ++i) {
						const usize base = frames[i].offset;
						const usize end = base + frames[i].size;
						usize p = base;
						bool tookSlice = false;
						while (p + (usize)hevcNalLenSize <= end) {
							uint32 len = 0;
							for (int32 k = 0; k < hevcNalLenSize; ++k)
								len = (len << 8) | bytes.Data()[p + k];
							p += (usize)hevcNalLenSize;
							if (p + len > end || len < 2)
								break;
							const int32 nalType = (bytes.Data()[p] >> 1) & 0x3F;
							if (nalType == 33 && !hevcHaveSps) {
								NkHevcSps s;
								if (NkHevcDecoder::ParseSps(bytes.Data() + p, len, s)) {
									hevcSps = s;
									hevcHaveSps = true;
								}
							} else if (nalType == 34 && !hevcHavePps) {
								NkHevcPps pp;
								if (NkHevcDecoder::ParsePps(bytes.Data() + p, len, pp)) {
									hevcPps = pp;
									hevcHavePps = true;
								}
							} else if (nalType <= 31 && !tookSlice) {
								NkFrameRef fr;
								fr.offset = p;
								fr.size = len;
								out.PushBack(fr);
								tookSlice = true;
							}
							p += len;
						}
					}
					if (out.Size() == 0)
						return false;
					frames = traits::NkMove(out);
					return true;
				}

				// --- Parse un flux élémentaire HEVC Annex-B brut (.265/.hevc) ---
				// Découpe tous les NAL (en-tête 2 octets), parse VPS/SPS/PPS en bande, puis
				// regroupe en IMAGES : une image commence à un NAL VCL avec
				// first_slice_segment_in_pic_flag=1 ; `frames[i]` pointe sur cette 1re slice VCL
				// (en-tête NAL inclus). Les slices dépendantes / 2e slices d'une même image
				// (x265 par défaut n'en émet pas) sont ignorées.
				bool ParseHevcAnnexB() {
					NkVector<NkHevcNal> nals;
					NkHevcDecoder::SplitNalsAnnexB(bytes.Data(), (usize)bytes.Size(), nals);
					for (uint64 i = 0; i < nals.Size(); ++i) {
						const uint8 *nd = bytes.Data() + nals[i].offset;
						if (nals[i].type == NK_HevcNalType_Sps && !hevcHaveSps) {
							NkHevcSps s;
							if (NkHevcDecoder::ParseSps(nd, nals[i].size, s)) {
								hevcSps = s;
								hevcHaveSps = true;
							}
						} else if (nals[i].type == NK_HevcNalType_Pps && !hevcHavePps) {
							NkHevcPps pp;
							if (NkHevcDecoder::ParsePps(nd, nals[i].size, pp)) {
								hevcPps = pp;
								hevcHavePps = true;
							}
						}
					}
					if (!hevcHaveSps || !hevcHavePps)
						return false;
					for (uint64 i = 0; i < nals.Size(); ++i) {
						if (nals[i].type > 31 || nals[i].layerId != 0)
							continue; // pas un NAL VCL de couche de base
						const uint8 *nd = bytes.Data() + nals[i].offset;
						NkHevcSliceHeader sh;
						if (!NkHevcDecoder::ParseSliceHeader(nd, nals[i].size, hevcSps, hevcPps, sh))
							continue;
						if (!sh.firstSliceSegmentInPic)
							continue; // 2e slice / slice dépendante de l'image courante
						NkFrameRef fr;
						fr.offset = nals[i].offset;
						fr.size = nals[i].size;
						frames.PushBack(fr);
					}
					if (frames.Size() == 0)
						return false;
					hevcNalLenSize = 0; // Annex-B : NAL déjà isolés dans `frames[]`
					codec = NkCodec::NK_Codec_HEVC;
					info.codec = NkString("hevc");
					info.container = NkString("hevc");
					info.fps = 25.0; // Annex-B : pas de cadence en bande -> repli 25
					HevcSetDimsFromSps();
					if (!HevcBuildPocTables())
						return false;
					info.frameCount = (int32)frames.Size();
					return true;
				}

				// Découpe chaque bloc en sous-trames VP9 (ParseSuperframe) puis lit l'en-tête
				// non compressé de chacune (ParseUncompressedHeader, SANS décoder) pour
				// classer clé/inter, affichée/masquée, et mettre en cache les champs requis
				// au décodage. `info.width/height` doivent déjà être posés (guess pour les
				// trames à taille héritée d'une référence, normatif seulement pour l'inter).
				bool Vp9ScanUnits() {
					vp9Units.Clear();
					vp9DisplayUnits.Clear();
					int32 currentColor = 0;		   // (V1) color_space de la dernière clé ou intra-only
					bool currentFullRange = false; // (V1) color_range de la même
					for (uint64 i = 0; i < frames.Size(); ++i) {
						const uint8 *blockData = bytes.Data() + frames[i].offset;
						const usize blockSize = frames[i].size;
						NkVp9Superframe sf;
						if (!NkVp9Decoder::ParseSuperframe(blockData, blockSize, sf))
							return false;
						for (int32 fr = 0; fr < sf.count; ++fr) {
							NkVp9FrameHeader hdr;
							if (!NkVp9Decoder::ParseUncompressedHeader(blockData + sf.offsets[fr], sf.sizes[fr], hdr,
																	   info.width, info.height))
								return false;
							Vp9Unit u;
							u.blockIdx = (int32)i;
							u.subOffset = sf.offsets[fr];
							u.subSize = sf.sizes[fr];
							u.showFrame = hdr.showFrame;
							u.showExistingFrame = hdr.showExistingFrame;
							u.frameToShowMapIdx = hdr.frameToShowMapIdx;
							u.isKeyOrIntraOnly =
								!hdr.showExistingFrame && (hdr.frameType == NK_Vp9FrameType_Key_Frame || hdr.intraOnly);
							u.errorResilient = hdr.errorResilient;
							u.refFrameIdx[0] = hdr.refFrameIdx[0];
							u.refFrameIdx[1] = hdr.refFrameIdx[1];
							u.refFrameIdx[2] = hdr.refFrameIdx[2];
							u.refreshFrameFlags = hdr.refreshFrameFlags;
							u.width = hdr.width;
							u.height = hdr.height;
							if (u.isKeyOrIntraOnly) {
								currentColor = hdr.colorSpace;
								currentFullRange = hdr.colorRangeFull;
							}
							u.colorSpace = currentColor;
							u.colorRangeFull = currentFullRange;
							vp9Units.PushBack(u);
							if (hdr.showFrame || hdr.showExistingFrame)
								vp9DisplayUnits.PushBack((int32)(vp9Units.Size() - 1));
						}
					}
					if (vp9DisplayUnits.Size() > 0) {
						// (14/12/2026, unkeny-video, V1) la couleur que dit le flux, connue dès l'ouverture
						const Vp9Unit &first = vp9Units[(uint64)vp9DisplayUnits[0]];
						info.matrix = MatrixName(MatrixFromVp9(first.colorSpace));
						info.fullRange = first.colorRangeFull;
					}
					return vp9DisplayUnits.Size() > 0;
				}

				// Parse un AVCDecoderConfigurationRecord (mêmes octets pour la boîte `avcC` ISOBMFF
				// ET `CodecPrivate` EBML/Matroska V_MPEG4/ISO/AVC — seul le wrapper de boîte diffère,
				// absent côté EBML) : extrait SPS/PPS (1er jeu seulement, comme l'original) +
				// `nalLenSize`, et borne `h264ReorderMax` via `max_num_ref_frames` du SPS. Partagé par
				// ParseMov (MP4/MOV) et ParseWebm (MKV/WebM).
				void ParseAvcCBytes(const uint8 *p, usize n) {
					if (n < 7)
						return;
					nalLenSize = (p[4] & 3) + 1;
					usize pos = 5;
					const int32 numSps = p[pos] & 0x1F;
					++pos;
					for (int32 s = 0; s < numSps && pos + 2 <= n; ++s) {
						const int32 len = (int32)RdU16BE(p + pos);
						pos += 2;
						if (pos + (usize)len > n)
							break;
						if (s == 0)
							for (int32 i = 0; i < len; ++i)
								h264Sps.PushBack(p[pos + i]);
						pos += (usize)len;
					}
					if (pos < n) {
						const int32 numPps = p[pos];
						++pos;
						for (int32 s = 0; s < numPps && pos + 2 <= n; ++s) {
							const int32 len = (int32)RdU16BE(p + pos);
							pos += 2;
							if (pos + (usize)len > n)
								break;
							if (s == 0)
								for (int32 i = 0; i < len; ++i)
									h264Pps.PushBack(p[pos + i]);
							pos += (usize)len;
						}
					}
					NkH264Sps sps;
					if (h264Sps.Size() > 0 && NkH264Decoder::ParseSps(h264Sps.Data(), (usize)h264Sps.Size(), sps) &&
						sps.valid) {
						int32 rm = sps.numRefFrames;
						h264ReorderMax = rm < 1 ? 1 : (rm > 16 ? 16 : rm);
						// (14/12/2026, unkeny-video, V1) la couleur que dit le flux, connue dès l'ouverture
						info.matrix = MatrixName(MatrixFromH264(sps.matrixCoeffs));
						info.fullRange = sps.fullRange != 0;
					}
				}

				// Index des images clés (IDR) en ORDRE DE DÉCODAGE, requis pour SeekFrame : un
				// échantillon AVCC peut contenir plusieurs NAL (longueur-préfixées, `nalLenSize`
				// octets) ; il est IDR si l'une d'elles a type=5. Scan une seule fois à l'ouverture
				// (pas de décodage, juste les en-têtes NAL). Partagé par ParseMov/ParseWebm (AVCC,
				// longueur-préfixé) ET ParseTs (Annex-B, start codes — `backend` DOIT être posé
				// AVANT cet appel pour ces deux conventions, contrairement à `nalLenSize`).
				void ScanH264Keyframes() {
					h264Keyframe.Resize(frames.Size());
					for (uint64 i = 0; i < frames.Size(); ++i) {
						const uint8 *s = bytes.Data() + frames[i].offset;
						const usize sz = frames[i].size;
						bool idr = false;
						if (backend == NkBackend::NK_Backend_TS) {
							NkVector<NkH264Nal> nals;
							NkH264Decoder::SplitNalsAnnexB(s, sz, nals);
							for (uint64 k = 0; k < nals.Size(); ++k)
								if (nals[k].type == 5) {
									idr = true;
									break;
								}
						} else {
							usize p = 0;
							while (p + (usize)nalLenSize <= sz) {
								uint32 len = 0;
								for (int32 k = 0; k < nalLenSize; ++k)
									len = (len << 8) | s[p + k];
								p += (usize)nalLenSize;
								if (p + len > sz)
									break;
								if (len > 0 && (s[p] & 0x1F) == 5) {
									idr = true;
									break;
								}
								p += len;
							}
						}
						h264Keyframe[i] = idr;
					}
				}

#include "NKMedia/Video/NkVideoReaderContainers.inl" // lecture des conteneurs : AVI, MOV/MP4, WebM, IVF, TS, Ogg, FLV, suites d'images

#include "NKMedia/Video/NkVideoReaderDecode.inl" // Decode : une image vers RGBA, pour chaque codec
		};

		NkVideoReader::NkVideoReader() {
			mImpl = (Impl *)memory::NkAlloc(sizeof(Impl));
			if (mImpl)
				new (mImpl) Impl();
		}

		NkVideoReader::~NkVideoReader() {
			if (mImpl) {
				mImpl->~Impl();
				memory::NkFree(mImpl);
				mImpl = nullptr;
			}
		}

		void NkVideoReader::Close() {
			if (!mImpl)
				return;
			mImpl->~Impl();
			new (mImpl) Impl();
		}

		bool NkVideoReader::IsOpen() const {
			return mImpl && mImpl->backend != NkBackend::NK_Backend_None;
		}

		const NkVideoReaderInfo &NkVideoReader::Info() const {
			return mImpl->info;
		}

		int32 NkVideoReader::CurrentIndex() const {
			if (!mImpl)
				return -1;
			// ⚠️ Le chemin H264 (ReadFrame ci-dessus) réordonne par POC et avance
			// `h264OutCount` (ordre d'AFFICHAGE), PAS `cursor` (qui reste figé à sa valeur de
			// SeekFrame pour ce codec) -> un appelant qui compare CurrentIndex() à une cible
			// (ex. rattrapage vidéo/audio de NkVideoPlayer) ne voyait JAMAIS de progression et
			// bouclait donc à chaque tick jusqu'à épuiser son budget de temps, même une fois
			// rattrapé (cause réelle de la lenteur perçue, indépendante du débit du décodeur).
			if (mImpl->codec == NkCodec::NK_Codec_H264)
				return mImpl->h264OutCount;
			if (mImpl->codec == NkCodec::NK_Codec_HEVC)
				return mImpl->hevcOutCount;
			return mImpl->cursor;
		}

		bool NkVideoReader::Open(const char *path) {
			if (!mImpl || !path)
				return false;
			Close();

			// Dossier => séquence d'images.
			if (NkDirectory::Exists(path)) {
				if (mImpl->ParseSequence(path)) {
					mImpl->backend = NkBackend::NK_Backend_Sequence;
					mImpl->cursor = 0;
					return true;
				}
				return false;
			}

			mImpl->bytes = NkFile::ReadAllBytes(path);
			if (mImpl->bytes.Size() < 12)
				return false;
			const uint8 *d = mImpl->bytes.Data();

			// AVI (RIFF....AVI )
			if (Tag(d, 'R', 'I', 'F', 'F') && Tag(d + 8, 'A', 'V', 'I', ' ')) {
				if (mImpl->ParseAvi()) {
					mImpl->backend = NkBackend::NK_Backend_AVI;
					mImpl->cursor = 0;
					return true;
				}
				return false;
			}

			// ISOBMFF (....ftyp) => MOV/MP4 : démux piste vidéo (MJPEG décodé ; H264 = métadonnées
			// seules pour l'instant, décodeur dédié à venir -> ReadFrame renverra false).
			if (mImpl->bytes.Size() >= 12 && Tag(d + 4, 'f', 't', 'y', 'p')) {
				if (mImpl->ParseMov()) {
					mImpl->backend = NkBackend::NK_Backend_MOV;
					mImpl->cursor = 0;
					return true;
				}
				return false;
			}

			// EBML (Matroska/WebM), magie 0x1A45DFA3 : pistes vidéo VP8/VP9/AV1/HEVC/H264
			// (autres codecs -> ParseWebm échoue proprement).
			if (mImpl->bytes.Size() >= 4 && d[0] == 0x1A && d[1] == 0x45 && d[2] == 0xDF && d[3] == 0xA3) {
				if (mImpl->ParseWebm()) {
					mImpl->backend = NkBackend::NK_Backend_WebM;
					mImpl->cursor = 0;
					return true;
				}
				return false;
			}

			// FLV (Flash Video), magie "FLV" : piste vidéo H264 uniquement (Sorenson/VP6/Screen
			// Video -> ParseFlv échoue proprement, pas de décodeur).
			if (mImpl->bytes.Size() >= 13 && d[0] == 'F' && d[1] == 'L' && d[2] == 'V') {
				if (mImpl->ParseFlv()) {
					mImpl->cursor = 0; // backend déjà posé par ParseFlv
					return true;
				}
				return false;
			}

			// IVF (magie "DKIF") : conteneur brut minimal — VP8, VP9 et AV1 gérés.
			if (mImpl->bytes.Size() >= 32 && d[0] == 'D' && d[1] == 'K' && d[2] == 'I' && d[3] == 'F') {
				if (mImpl->ParseIvf()) {
					mImpl->backend = NkBackend::NK_Backend_IVF;
					mImpl->cursor = 0;
					return true;
				}
				return false;
			}

			// Ogg (magie "OggS") : flux logique Theora (piste Vorbis ignorée). Un Ogg
			// audio pur (sans Theora) -> ParseOgv échoue proprement (Probe négatif).
			if (mImpl->bytes.Size() >= 27 && d[0] == 'O' && d[1] == 'g' && d[2] == 'g' && d[3] == 'S') {
				if (mImpl->ParseOgv()) {
					mImpl->backend = NkBackend::NK_Backend_OGV;
					mImpl->cursor = 0;
					return true;
				}
				return false;
			}

			// Flux élémentaire MPEG-2 Video brut (.m2v) : start code de sequence header
			// (00 00 01 B3) en tête de fichier. Décodé ENTIÈREMENT à l'ouverture
			// (NkMpeg2Decoder::DecodeAll rend les images en ordre d'affichage).
			if (mImpl->bytes.Size() >= 8 && d[0] == 0x00 && d[1] == 0x00 && d[2] == 0x01 && d[3] == 0xB3) {
				if (mImpl->ParseMpeg2Es()) {
					mImpl->backend = NkBackend::NK_Backend_MPEG2_ES;
					mImpl->cursor = 0;
					return true;
				}
				return false;
			}

			// TS/M2TS : paquets 188 (ou 192 avec préfixe M2TS) de sync byte 0x47. Pistes vidéo
			// H264 (stream_type 0x1B) et MPEG-2 (0x02) ; HEVC -> ParseTs échoue proprement.
			if (DetectTsPacketSize(d, mImpl->bytes.Size()) != 0) {
				if (mImpl->ParseTs()) {
					mImpl->cursor = 0; // backend déjà posé par ParseTs (avant ScanH264Keyframes)
					return true;
				}
				return false;
			}

			// Flux élémentaire HEVC/H.265 Annex-B brut (.265/.hevc) : start code + en-tête NAL
			// HEVC 2 octets, distingué d'un ES H.264 par la présence d'un VPS/SPS HEVC (type
			// 32/33). Placé en dernier : aucun magic de conteneur ci-dessus n'est masqué.
			if (LooksLikeHevcAnnexB(d, mImpl->bytes.Size())) {
				if (mImpl->ParseHevcAnnexB()) {
					mImpl->backend = NkBackend::NK_Backend_HEVC_Annex_B;
					mImpl->cursor = 0;
					return true;
				}
				return false;
			}

			return false;
		}

		bool NkVideoReader::ReadFrame(NkVideoFrame &out) {
			if (!IsOpen())
				return false;
			Impl *m = mImpl;

			// ── Chemin H.264 : réordonnancement POC (décodage bitstream → affichage POC) ──
			// Les B se décodent dans le désordre ; on bufferise et on ressort par POC croissant.
			// Le tri utilise un POC GLOBAL monotone (gopBase + poc) : l'IDR d'un nouveau GOP a poc=0
			// mais un gopBase plus grand, donc il s'affiche APRÈS tout le GOP précédent. Le POC min
			// du buffer est ainsi toujours la prochaine image à afficher, sans flush explicite.
			if (m->codec == NkCodec::NK_Codec_H264) {
				const int32 count = m->info.frameCount;
				for (;;) {
					// Sortir une image si le buffer est assez rempli (ou plus rien à décoder).
					const bool noMoreInput = (m->h264DecodeCursor >= count);
					const bool canOutput =
						m->h264Reorder.Size() > 0 && ((int32)m->h264Reorder.Size() > m->h264ReorderMax || noMoreInput);
					if (canOutput) {
						uint64 best = 0;
						for (uint64 k = 1; k < m->h264ReorderKey.Size(); ++k)
							if (m->h264ReorderKey[k] < m->h264ReorderKey[best])
								best = k;
						// PERF : DEPLACE (traits::NkMove) au lieu de COPIER — `out` et chaque élément
						// décalé pendant la compaction embarquent le buffer RGBA COMPLET de l'image
						// (~1 Mo à 720x360) ; une copie par assignation ici (au lieu d'un move) refaisait
						// jusqu'à ~4-5 copies de 1 Mo PAR IMAGE SORTIE (trouvé par échantillonnage gdb :
						// 6/8 relevés de pile du thread principal étaient dans NkVector<uint8>::operator=
						// appelé DIRECTEMENT depuis ReadFrame — même famille de bug que le DPB de
						// NkH264Decoder, ici sur le buffer de réordonnancement POC).
						out = traits::NkMove(m->h264Reorder[best]);
						// Retirer l'élément `best` (compaction).
						for (uint64 k = best + 1; k < m->h264Reorder.Size(); ++k) {
							m->h264Reorder[k - 1] = traits::NkMove(m->h264Reorder[k]);
							m->h264ReorderKey[k - 1] = m->h264ReorderKey[k];
						}
						m->h264Reorder.Resize(m->h264Reorder.Size() - 1);
						m->h264ReorderKey.Resize(m->h264ReorderKey.Size() - 1);
						out.index = m->h264OutCount; // ordre d'AFFICHAGE
						out.timestampMs =
							(m->info.fps > 0.0) ? (int64)((double)m->h264OutCount * 1000.0 / m->info.fps) : 0;
						++m->h264OutCount;
						return true;
					}
					if (noMoreInput)
						return false; // buffer vide et plus d'entrée -> fin
					// Décoder le prochain sample (ordre bitstream).
					NkVideoFrame f;
					const int32 idx = m->h264DecodeCursor;
					if (!m->Decode(idx, f)) {
						++m->h264DecodeCursor;
						continue; // sample non décodable -> on saute (ex. cas non géré)
					}
					if (m->lastIsIdr && idx != 0)
						m->h264GopBase += 1000000;				// nouveau GOP -> POC repart, on décale la clé globale
					f.timestampMs = 0;							// recalculé à la sortie (ordre d'affichage)
					m->h264Reorder.PushBack(traits::NkMove(f)); // f inutilisée après (évite une copie de ~1 Mo)
					m->h264ReorderKey.PushBack(m->h264GopBase + (int64)m->lastPoc);
					++m->h264DecodeCursor;
				}
			}

			// ── Chemin HEVC : réordonnancement décodage→affichage par clé POC globale ──
			// Les B (bi-prédiction) se décodent dans le désordre. On bufferise les images RGBA
			// décodées et on sort la plus petite clé d'affichage dès qu'aucune image restant à
			// décoder ne peut avoir une clé plus petite (min suffixe précalculé) — réordonnancement
			// EXACT, sans heuristique de profondeur B. `Decode` est appelé en ORDRE DÉCODAGE (donc
			// le DPB HEVC évolue correctement, comme pour H264).
			if (m->codec == NkCodec::NK_Codec_HEVC) {
				const int32 count = m->info.frameCount;
				// Récolte du décodage-anticipé lancé au retour précédent : le résultat
				// est intégré EXACTEMENT comme l'aurait fait le décodage synchrone
				// ci-dessous (mêmes données, même ordre) — le préfetch ne change que
				// l'heure d'exécution, jamais la sortie.
				if (m->hevcPrefetchPending) {
					m->HevcPrefetchWait();
					m->hevcPrefetchPending = false;
					if (m->hevcPrefetchIdx == m->hevcDecodeCursor) {
						if (m->hevcPrefetchOk) {
							m->hevcPrefetchFrame.timestampMs = 0;
							m->hevcReorder.PushBack(traits::NkMove(m->hevcPrefetchFrame));
							m->hevcReorderKey.PushBack(m->hevcGlobalKey[(uint64)m->hevcPrefetchIdx]);
						}
						++m->hevcDecodeCursor; // échec inclus : on saute, comme le chemin synchrone
					}
				}
				for (;;) {
					const bool noMoreInput = (m->hevcDecodeCursor >= count);
					int64 minRemaining = 0x7FFFFFFFFFFFFFFFLL;
					if (!noMoreInput)
						minRemaining = m->hevcSuffixMinKey[(uint64)m->hevcDecodeCursor];
					uint64 best = 0;
					bool canOutput = false;
					if (m->hevcReorder.Size() > 0) {
						for (uint64 k = 1; k < m->hevcReorderKey.Size(); ++k)
							if (m->hevcReorderKey[k] < m->hevcReorderKey[best])
								best = k;
						if (noMoreInput || m->hevcReorderKey[best] < minRemaining)
							canOutput = true;
					}
					if (canOutput) {
						// NkMove : `out` et les éléments décalés embarquent le buffer RGBA complet.
						out = traits::NkMove(m->hevcReorder[best]);
						for (uint64 k = best + 1; k < m->hevcReorder.Size(); ++k) {
							m->hevcReorder[k - 1] = traits::NkMove(m->hevcReorder[k]);
							m->hevcReorderKey[k - 1] = m->hevcReorderKey[k];
						}
						m->hevcReorder.Resize(m->hevcReorder.Size() - 1);
						m->hevcReorderKey.Resize(m->hevcReorderKey.Size() - 1);
						out.index = m->hevcOutCount; // ordre d'AFFICHAGE
						out.timestampMs =
							(m->info.fps > 0.0) ? (int64)((double)m->hevcOutCount * 1000.0 / m->info.fps) : 0;
						++m->hevcOutCount;
						// Décodage-anticipé : lancer le PROCHAIN décodage (ordre
						// bitstream) pendant que l'appelant consomme `out`. La tâche a
						// l'exclusivité de Impl jusqu'à la récolte (tout point d'entrée
						// re-synchronise via HevcPrefetchWait). Réservé aux pools d'au
						// moins 2 workers : le parallel-for interne de la conversion a
						// besoin d'un worker libre pour ses helpers.
						if (m->hevcDecodeCursor < count && !m->hevcPrefetchPending &&
							ReaderPool().GetNumWorkers() >= 2 && NkHevcDecoder::GetThreadCount() > 1) {
							m->hevcPrefetchPending = true;
							m->hevcPrefetchDone.Store(0);
							m->hevcPrefetchIdx = m->hevcDecodeCursor;
							Impl *im = m;
							ReaderPool().Enqueue([im]() {
								im->hevcPrefetchOk = im->Decode(im->hevcPrefetchIdx, im->hevcPrefetchFrame);
								im->hevcPrefetchDone.Store(1);
							});
						}
						return true;
					}
					if (noMoreInput)
						return false; // buffer vide et plus d'entrée -> fin
					NkVideoFrame f;
					const int32 idx = m->hevcDecodeCursor;
					if (!m->Decode(idx, f)) {
						++m->hevcDecodeCursor;
						continue; // image non décodable -> on saute
					}
					f.timestampMs = 0;
					m->hevcReorder.PushBack(traits::NkMove(f));
					m->hevcReorderKey.PushBack(m->hevcGlobalKey[(uint64)idx]);
					++m->hevcDecodeCursor;
				}
			}

			// ── Autres codecs (MJPEG, RGB brut, séquences) : ordre décodage == affichage ──
			if (m->cursor >= m->info.frameCount)
				return false;
			if (!m->Decode(m->cursor, out))
				return false;
			out.timestampMs = (m->info.fps > 0.0) ? (int64)((double)m->cursor * 1000.0 / m->info.fps) : 0;
			m->cursor++;
			return true;
		}

		bool NkVideoReader::SeekFrame(int32 index) {
			if (!IsOpen() || index < 0 || index >= mImpl->info.frameCount)
				return false;
			Impl *m = mImpl;
			// ⚠️ H264 : `cursor` seul (ci-dessous) ne veut RIEN dire pour ce codec — le chemin de
			// lecture (ReadFrame) utilise un état de réordonnancement POC séparé qu'il faut
			// repositionner explicitement, sinon SeekFrame est un no-op silencieux (bug trouvé et
			// documenté 2026-07-21, voir ROADMAP).
			if (m->codec == NkCodec::NK_Codec_H264) {
				// Approximation ordre-décodage ≈ ordre-affichage (exacte aux limites de GOP ; l'écart
				// ailleurs = au plus `h264ReorderMax` B en attente, quelques images) : cherche la
				// DERNIÈRE image clé (IDR) à un index de décodage <= `index`, repart de là, puis
				// redécode en avant — coût normal pour tout lecteur H264 (distance au GOP précédent).
				int32 kf = 0;
				for (int32 i = 0; i <= index && i < (int32)m->h264Keyframe.Size(); ++i)
					if (m->h264Keyframe[(uint64)i])
						kf = i;
				m->h264DecodeCursor = kf;
				m->h264OutCount = kf; // exact à la limite de GOP (l'IDR est la 1re image affichée de son GOP)
				m->h264Reorder.Resize(0);
				m->h264ReorderKey.Resize(0);
				m->lastIsIdr = false; // redécouvert au 1er ReadFrame (décodera l'IDR -> vide h264Dpb)
			}
			if (m->codec == NkCodec::NK_Codec_HEVC) {
				// Joindre + JETER un éventuel décodage-anticipé en vol : le DPB est
				// vidé juste en dessous, l'état redevient cohérent quel que soit
				// l'avancement de la tâche (elle ne touche que hevcDpb/prefetch*).
				m->HevcPrefetchWait();
				m->hevcPrefetchPending = false;
				// Comme H264 : repart de la DERNIÈRE image IRAP (IDR/CRA/BLA) à un index de décodage
				// <= `index` (approximation ordre-décodage ≈ ordre-affichage), vide le DPB + le buffer
				// de réordonnancement, puis redécode en avant.
				int32 kf = 0;
				for (int32 i = 0; i <= index && i < (int32)m->hevcKeyframe.Size(); ++i)
					if (m->hevcKeyframe[(uint64)i])
						kf = i;
				m->hevcDecodeCursor = kf;
				m->hevcOutCount = kf; // exact à la limite de GOP (l'IRAP est la 1re image affichée)
				m->hevcReorder.Resize(0);
				m->hevcReorderKey.Resize(0);
				m->hevcDpb.Clear(); // les références du GOP précédent ne valent plus après resynchro
			}
			m->cursor = index;
			return true;
		}

		bool NkVideoReader::SelfTest() {
			// 1) Écrit un petit AVI MJPEG via NkVideoWriter (motif RGBA simple).
			const int32 W = 64, H = 48, N = 8;
			const char *path = "nkvideoreader_selftest.avi";
			{
				NkVideoWriter wr;
				NkVideoConfig cfg;
				cfg.width = W;
				cfg.height = H;
				cfg.fpsNum = 10;
				cfg.fpsDen = 1;
				cfg.codec = NkVideoCodec::NK_VideoCodec_MJPEG;
				cfg.container = NkVideoContainer::NK_VideoContainer_AVI;
				cfg.quality = 92;
				if (!wr.Open(path, cfg))
					return false;
				NkVector<nk_uint8> frame;
				frame.Resize((uint64)W * (uint64)H * 4u);
				for (int32 f = 0; f < N; ++f) {
					for (int32 i = 0; i < W * H; ++i) {
						frame[(uint64)i * 4 + 0] = (uint8)((i + f * 16) & 0xFF);
						frame[(uint64)i * 4 + 1] = (uint8)((i * 2 + f * 8) & 0xFF);
						frame[(uint64)i * 4 + 2] = (uint8)((f * 32) & 0xFF);
						frame[(uint64)i * 4 + 3] = 255;
					}
					if (!wr.WriteFrame(frame.Data(), NkVideoInputFormat::NK_VideoInputFormat_RGBA32))
						return false;
				}
				wr.Close();
			}

			// 2) Relit l'AVI et vérifie dimensions + nombre d'images + pixels plausibles.
			NkVideoReader rd;
			if (!rd.Open(path))
				return false;
			if (rd.Info().width != W || rd.Info().height != H)
				return false;
			int32 count = 0;
			bool nonZero = false;
			NkVideoFrame fr;
			while (rd.ReadFrame(fr)) {
				if (fr.width != W || fr.height != H || fr.rgba.Size() != (uint64)W * (uint64)H * 4u)
					return false;
				for (uint64 i = 0; i < fr.rgba.Size(); ++i)
					if (fr.rgba[i] != 0) {
						nonZero = true;
						break;
					}
				++count;
			}
			return count == N && nonZero;
		}

		// (10/12/2026) Aller-retour H.264 : NkH264Encoder -> mp4 -> NkVideoReader.
		// Le défaut qu'il garde : l'objet rouge d'un film d'Unkeny, présent dans la capture PNG, ABSENT du mp4
		// relu (Chrome, lui, le voyait : l'encodeur était juste). Deux causes dans le lecteur : seule la
		// 1re tranche était décodée (l'encodeur en écrit une par coeur), et la pleine plage signalée par la
		// VUI était ignorée (tout assombri). Image 320x320 = 20 rangées de MB, 4 tranches forcées.
		// CRITÈRES (écrits AVANT la mesure) :
		//  - chaque scénario : images relues = écrites ; taille relue = écrite ;
		//  - écart moyen absolu (toute l'image, R G B) <= 3,0 par image (QP 18, aplats : quasi exact) ;
		//  - aplat rouge (gop 1) : centre et trois coins R >= 235, G <= 20, B <= 20 ;
		//  - carré rouge 64x64 (x 128..191, y 176..239, 3e tranche) sur fond 20,23,31 (gop 1 puis 30) : centre
		//    du carré R > 200, G < 60, B < 60 ; fond en (32,32), (32,300), (300,208) à 6 près par canal ;
		//  - carré qui bouge de 8 px par image (gop 30, 12 images : 1 IDR + 11 P) : centre du carré à SA
		//    position de chaque image R > 200, G < 60, B < 60 (les P sont bien appliquées).
		int32 NkVideoReader::SelfTestH264(const char *folder, NkString &report) {
			const int32 W = 320, H = 320;
			const uint8 backgroundR = 20, backgroundG = 23, backgroundB = 31;
			int32 failures = 0;
			auto criterion = [&](bool ok, const NkString &text) {
				report += ok ? "  [ OK ] " : "  [ECHEC] ";
				report += text.CStr();
				report += "\n";
				if (!ok)
					++failures;
			};
			// Une image source : fond (ou aplat rouge), carré rouge en (cx, 176) si cx >= 0.
			auto source = [&](NkVector<nk_uint8> &rgb, bool flat, int32 cx) {
				rgb.Resize((uint64)W * H * 3);
				for (int32 y = 0; y < H; ++y)
					for (int32 x = 0; x < W; ++x) {
						const bool red = flat || (cx >= 0 && x >= cx && x < cx + 64 && y >= 176 && y < 240);
						nk_uint8 *p = &rgb[((uint64)y * W + x) * 3];
						p[0] = red ? 255 : backgroundR;
						p[1] = red ? 0 : backgroundG;
						p[2] = red ? 0 : backgroundB;
					}
			};

			struct Scenario {
					const char *name;
					bool flat;
					int32 gop, images, step; // pas : déplacement du carré par image (0 = fixe)
			};

			const Scenario sc[] = {
				{"aplat_gop1", true, 1, 4, 0},
				{"carre_gop1", false, 1, 4, 0},
				{"carre_gop30", false, 30, 4, 0},
				{"bouge_gop30", false, 30, 12, 8},
			};
			for (const Scenario &s : sc) {
				const NkString path =
					NkString::Format("%s%snkvideoreader_h264_%s.mp4", folder ? folder : "", folder ? "/" : "", s.name);
				auto xSquare = [&](int32 f) {
					// Abscisse du carré témoin, ou -1.
					return s.flat ? -1 : (s.step ? 16 + s.step * f : 128);
				};
				{
					NkH264Encoder enc;
					enc.slices = 4; // plusieurs tranches par image : c'est ce que le lecteur ratait
					if (!enc.Open(path.CStr(), W, H, 30, 1, 18, s.gop)) {
						criterion(false, NkString::Format("%s : ouverture de l'encodeur", s.name));
						continue;
					}
					NkVector<nk_uint8> rgb;
					for (int32 f = 0; f < s.images; ++f) {
						source(rgb, s.flat, xSquare(f));
						enc.WriteFrame(rgb.Data(), NkVideoInputFormat::NK_VideoInputFormat_RGB24);
					}
					enc.Close();
				}
				NkVideoReader rd;
				if (!rd.Open(path.CStr())) {
					criterion(false, NkString::Format("%s : %s ne s'ouvre pas", s.name, path.CStr()));
					continue;
				}
				NkVideoFrame fr;
				NkVector<nk_uint8> rgb;
				int32 framesRead = 0, wrongSize = 0, deviationTooLarge = 0, redMissing = 0, backgroundWrong = 0;
				double worstDeviation = 0.0;
				NkString detail;
				while (rd.ReadFrame(fr)) {
					const int32 f = framesRead++;
					if (fr.width != W || fr.height != H || fr.rgba.Size() != (uint64)W * H * 4) {
						++wrongSize;
						continue;
					}
					source(rgb, s.flat, xSquare(f));
					double sum = 0.0;
					for (int32 i = 0; i < W * H; ++i)
						for (int32 k = 0; k < 3; ++k) {
							const int32 d = (int32)fr.rgba[(uint64)i * 4 + k] - (int32)rgb[(uint64)i * 3 + k];
							sum += (double)(d < 0 ? -d : d);
						}
					const double deviation = sum / (double)(W * H * 3);
					if (deviation > worstDeviation)
						worstDeviation = deviation;
					if (deviation > 3.0)
						++deviationTooLarge;
					auto px = [&](int32 x, int32 y, int32 k) -> int32 {
						// Pixel voisin dans la direction filtrée.
						return fr.rgba[((uint64)y * W + x) * 4 + k];
					};
					auto isRed = [&](int32 x, int32 y) {
						return s.flat ? (px(x, y, 0) >= 235 && px(x, y, 1) <= 20 && px(x, y, 2) <= 20)
									  : (px(x, y, 0) > 200 && px(x, y, 1) < 60 && px(x, y, 2) < 60);
					};
					auto isBackground = [&](int32 x, int32 y) {
						auto isNear = [](int32 a, int32 b) {
							// Égalité à six niveaux près.
							return (a - b <= 6) && (b - a <= 6);
						};
						return isNear(px(x, y, 0), backgroundR) && isNear(px(x, y, 1), backgroundG) &&
							   isNear(px(x, y, 2), backgroundB);
					};
					const int32 cx = xSquare(f);
					const int32 rx = s.flat ? W / 2 : cx + 32, ry = s.flat ? H / 2 : 208;
					bool redOk = isRed(rx, ry);
					if (s.flat)
						redOk = redOk && isRed(4, 4) && isRed(W - 5, H - 5) && isRed(4, H - 5);
					if (!redOk) {
						++redMissing;
						if (detail.Empty())
							detail = NkString::Format(" ; image %d, (%d,%d) = %d,%d,%d", (int)f, (int)rx, (int)ry,
													  (int)px(rx, ry, 0), (int)px(rx, ry, 1), (int)px(rx, ry, 2));
					}
					if (!s.flat && !s.step &&
						!(isBackground(32, 32) && isBackground(32, 300) && isBackground(300, 208))) {
						++backgroundWrong;
						if (detail.Empty())
							detail = NkString::Format(" ; image %d, fond (32,300) = %d,%d,%d", (int)f,
													  (int)px(32, 300, 0), (int)px(32, 300, 1), (int)px(32, 300, 2));
					}
				}
				criterion(framesRead == s.images && wrongSize == 0,
						  NkString::Format("%s : %d image(s) relue(s) sur %d, %d de taille fausse", s.name,
										   (int)framesRead, (int)s.images, (int)wrongSize));
				criterion(framesRead > 0 && deviationTooLarge == 0,
						  NkString::Format("%s : écart moyen <= 3,0 (pire %.2f, %d image(s) au-delà)", s.name,
										   worstDeviation, (int)deviationTooLarge));
				criterion(framesRead > 0 && redMissing == 0 && backgroundWrong == 0,
						  NkString::Format("%s : rouge là où il doit (%d manque(s)), fond juste (%d faux)%s", s.name,
										   (int)redMissing, (int)backgroundWrong, detail.CStr()));
			}
			return failures;
		}

		// =============================================================================
		// (14/12/2026, unkeny-video, V1) LE BANC DES COULEURS
		// Deux petites vidéos FABRIQUÉES par nous, versionnées dans Kernel/Runtime/NKMedia/tests/medias :
		//   - couleurs_bt709_vp9.webm : 192 x 96, 40 images, VP9 profil 0, BT.709 PLEINE plage (color_space 2,
		//     color_range 1). Encodée par Edge sans tête (MediaRecorder, encodeur VP9 du navigateur) sur un
		//     canevas qui peint la mire ; page servie sur 127.0.0.1, aucun réseau (outil fabrique_vp9.py, mode
		//     « mire », du dossier Tests/agents_14-10/unkeny-video de l'agent unkeny-video, 14/12/2026).
		//   - couleurs_bt709_h264.mp4 : 192 x 96, 30 images, H.264 Constrained Baseline, BT.709 plage LIMITÉE
		//     (VUI matrix_coefficients 1, video_full_range_flag 0). Encodée par ffmpeg 8.1.2 (Media Foundation
		//     h264_mf, conversion scale=out_color_matrix=bt709:out_range=tv, VUI posée par h264_metadata) depuis
		//     la mire en PPM (mire.py, même dossier).
		// La mire : 8 cases de 48 x 48 (4 colonnes, 2 rangées), couleurs ci-dessous. ffmpeg relit les centres à
		// 6 niveaux près au plus ; l'ancien lecteur (BT.601 en dur) s'en écartait de 24 (H.264) et 30 (VP9).
		// Critères par vidéo : elle s'ouvre ; la matrice et la plage lues sont celles du flux ; toutes ses images
		// sont lues ; aux centres des 8 cases, la première et la dernière image sont à kTolerance près de la mire.
		// Contre-épreuves : sColorsMutation = 1 (« video-bt601 ») et 2 (« video-plage-ignoree ») doivent
		// faire rougir les critères de couleur.
		// =============================================================================
		int32 NkVideoReader::sColorsMutation = 0;

		int32 NkVideoReader::SelfTestColors(const char *folder, NkString &report) {
			static const nk_uint8 kTestPattern[8][3] = {{200, 40, 40},	{40, 180, 60},	{40, 60, 200}, {220, 200, 40},
														{40, 190, 200}, {200, 50, 190}, {24, 24, 24},  {230, 230, 230}};
			const int32 kCase = 48, kWidth = 192, kHeight = 96;
			const int32 kTolerance = 8;

			struct Media {
					const char *file;
					const char *matrix;
					bool fullRange;
					int32 images;
			};

			static const Media kMedias[2] = {{"couleurs_bt709_vp9.webm", "bt709", true, 40},
											 {"couleurs_bt709_h264.mp4", "bt709", false, 30}};
			int32 failures = 0;
			auto criterion = [&](bool ok, const NkString &text) {
				report += ok ? "  [ OK ] " : "  [ECHEC] ";
				report += text.CStr();
				report += "\n";
				if (!ok)
					++failures;
			};
			auto same = [](const char *a, const char *b) {
				if (a == nullptr || b == nullptr)
					return false;
				while (*a != '\0' && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			};
			for (const Media &m : kMedias) {
				const NkString path = NkString::Format("%s%s%s", folder ? folder : "", folder ? "/" : "", m.file);
				NkVideoReader rd;
				if (!rd.Open(path.CStr())) {
					criterion(false, NkString::Format("%s : ne s'ouvre pas (%s)", m.file, path.CStr()));
					continue;
				}
				const NkVideoReaderInfo &in = rd.Info();
				criterion(same(in.matrix, m.matrix) && in.fullRange == m.fullRange,
						  NkString::Format("%s : couleur du flux lue %s, %s plage (attendu %s, %s plage)", m.file,
										   in.matrix ? in.matrix : "?", in.fullRange ? "pleine" : "limitée", m.matrix,
										   m.fullRange ? "pleine" : "limitée"));
				NkVideoFrame fr;
				int32 framesRead = 0, wrongSize = 0, worst = 0, worstCase = -1, worstImage = -1;
				NkString worstDetail;
				while (rd.ReadFrame(fr)) {
					const int32 f = framesRead++;
					if (fr.width != kWidth || fr.height != kHeight) {
						++wrongSize;
						continue;
					}
					if (f != 0 && f != m.images - 1)
						continue;
					for (int32 c = 0; c < 8; ++c) {
						const int32 x = (c % 4) * kCase + kCase / 2, y = (c / 4) * kCase + kCase / 2;
						const nk_uint8 *px = &fr.rgba[((uint64)y * (uint64)kWidth + (uint64)x) * 4u];
						for (int32 k = 0; k < 3; ++k) {
							const int32 d = (int32)px[k] - (int32)kTestPattern[c][k];
							const int32 a = d < 0 ? -d : d;
							if (a > worst) {
								worst = a;
								worstCase = c;
								worstImage = f;
								worstDetail = NkString::Format("lu %d,%d,%d pour %d,%d,%d", (int)px[0], (int)px[1],
															   (int)px[2], (int)kTestPattern[c][0],
															   (int)kTestPattern[c][1], (int)kTestPattern[c][2]);
							}
						}
					}
				}
				criterion(framesRead == m.images && wrongSize == 0,
						  NkString::Format("%s : %d images lues sur %d, %d de taille fausse", m.file, (int)framesRead,
										   (int)m.images, (int)wrongSize));
				criterion(framesRead == m.images && worst <= kTolerance,
						  NkString::Format(
							  "%s : centres des 8 cases à %d niveaux près (pire écart %d, case %d, image %d : %s)",
							  m.file, (int)kTolerance, (int)worst, (int)worstCase, (int)worstImage,
							  worstDetail.CStr()));
			}
			return failures;
		}

	} // namespace media
} // namespace nkentseu
