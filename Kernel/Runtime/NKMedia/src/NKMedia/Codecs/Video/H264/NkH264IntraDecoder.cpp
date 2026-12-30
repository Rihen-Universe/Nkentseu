/**
 * @file NkH264IntraDecoder.cpp
 * @brief DÉCODEUR H.264 INTRA (bricks 4-6) : macroblocs I_4x4 / I_16x16 + chroma ->
 *        prédiction intra + déquant + transformée inverse -> reconstruction YUV 4:2:0.
 * @details MIROIR EXACT de NkH264Encoder (mêmes tables kZigZag/LumaBlk/kCbpIntra, même
 *          prédiction Predict4x4, mêmes transformées NkH264Transform déjà implémentées).
 *          Baseline, CAVLC, sans déblocage (suffit pour valider bit-exact un flux no-deblock).
 *          Zero-STL, nkentseu::media.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKMedia/Codecs/Video/H264/NkH264Decoder.h"
#include "NKMedia/Codecs/Video/H264/NkH264BitReader.h"
#include "NKMedia/Codecs/Video/H264/NkH264Cavlc.h"
#include "NKMedia/Codecs/Video/H264/NkH264Transform.h"
#include "NKMedia/Codecs/Video/H264/NkH264Cabac.h"

// SIMD SSE2 (baseline garantie sur x86-64 ; pas de -march requis). Utilisé pour la
// compensation de mouvement (chemins intérieurs sans écrêtage). Fallback scalaire conservé.
#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__) || defined(_M_IX86)
#include <emmintrin.h>
#define NKH264_HAS_SSE2 1
#else
#define NKH264_HAS_SSE2 0
#endif

namespace nkentseu {
	namespace media {

		namespace {

#include "NKMedia/Codecs/Video/H264/NkH264IntraDecoderPredict.inl" // prédiction intra, pondération, compensation de mouvement, macroblocs intra CAVLC

#include "NKMedia/Codecs/Video/H264/NkH264IntraDecoderCabac.inl" // macroblocs P CAVLC, déblocage, éléments de syntaxe CABAC

#include "NKMedia/Codecs/Video/H264/NkH264IntraDecoderMacroblocks.inl" // macroblocs CABAC : chroma, intra, PCM, direct, P et B

		} // namespace

		bool NkH264Decoder::DecodeIdrFrame(const uint8 *annexB, usize size, NkH264Frame &out) {
			return DecodeFrame(annexB, size, nullptr, out);
		}

		bool NkH264Decoder::DecodeFrame(const uint8 *annexB, usize size, const NkH264Frame *ref, NkH264Frame &out) {
			// Wrapper mono-référence : liste de 0 ou 1 élément.
			const NkH264Frame *refs[1] = {ref};
			return DecodeFrame(annexB, size, ref ? refs : nullptr, ref ? 1 : 0, out);
		}

		bool NkH264Decoder::DecodeFrame(const uint8 *annexB, usize size, const NkH264Frame *const *refs, int32 numRefs,
										NkH264Frame &out) {
			NkVector<NkH264Nal> nals;
			SplitNalsAnnexB(annexB, size, nals);
			const uint8 *spsN = nullptr, *ppsN = nullptr, *idrN = nullptr;
			usize spsS = 0, ppsS = 0, idrS = 0;
			// (10/12/2026) TOUTES les tranches de l'image, dans l'ordre du flux. Avant, seule
			// la première était lue : nos mp4 (une tranche par coeur) ne montraient que la bande du haut,
			// le reste prolongeait le fond (l'objet rouge du film disparaissait au relu).
			NkVector<uint64> sliceNals;
			for (uint64 i = 0; i < nals.Size(); ++i) {
				const NkH264Nal &n = nals[i];
				if (n.type == 7 && !spsN) {
					spsN = annexB + n.offset;
					spsS = n.size;
				} else if (n.type == 8 && !ppsN) {
					ppsN = annexB + n.offset;
					ppsS = n.size;
				} else if (n.type == 5 || n.type == 1) { // tranche (IDR ou non)
					if (!idrN) {						 // 1re tranche : elle ouvre l'image
						idrN = annexB + n.offset;
						idrS = n.size;
					}
					sliceNals.PushBack(i);
				}
			}
			if (!spsN || !ppsN || !idrN)
				return false;

			NkH264Sps sps;
			NkH264Pps pps;
			if (!ParseSps(spsN, spsS, sps) || !ParsePps(ppsN, ppsS, pps, &sps))
				return false;
			// CABAC (entropyCodingMode==1) : géré pour les I-slices (voir dispatch plus bas) ;
			// P/B CABAC pas encore -> rejeté au dispatch.
			if (sps.frameMbsOnly != 1) // entrelacé non géré
				return false;

			// De-emulation + lecteur sur le slice IDR ; on lit l'en-tête inline puis les MB.
			// (10/12/2026) L'en-tête de tranche est lu par UNE fonction (readHeader), appelée
			// pour la première tranche puis pour chacune des suivantes : le code de lecture est celui d'avant,
			// déplacé tel quel ; seules ses déclarations sont sorties ici pour survivre d'une tranche à l'autre.
			struct ListMod {
					int32 idc = 0;			 // 0 = soustraire, 1 = ajouter
					int32 absDiffMinus1 = 0; // abs_diff_pic_num_minus1
			};

			NkVector<nk_uint8> rbsp;
			NkH264BitReader br;
			int32 nalRefIdc = 0, nalType = 0, firstMb = 0, sliceType = 0, st = 0;
			bool isI = false, isP = false, isB = false, isInter = false;
			int32 frameNum = 0, pocLsb = 0, pocMsb = 0, poc = 0;
			NkVector<ListMod> listMods, listMods1;
			bool hasLongTerm = false;
			int32 directSpatial = 1, numRefActive = 0, numRefActive1 = 0;
			int32 wpLumaDenom = 0, wpChromaDenom = 0;
			// [0] = liste L0, [1] = liste L1.
			int32 wpLumaW[2][16], wpLumaO[2][16], wpChromaW[2][16][2], wpChromaO[2][16][2];
			bool useWeighted = false, useImplicit = false;
			int32 cabacInitIdc = 0, qp = 0, disableDeblock = 0, alphaOff = 0, betaOff = 0;
			auto readHeader = [&](const uint8 *nalP, usize nalS) -> bool {
				Deemul(nalP + 1, nalS - 1, rbsp);
				br = NkH264BitReader(rbsp.Data(), (usize)rbsp.Size());
				nalRefIdc = (nalP[0] >> 5) & 3;

				nalType = nalP[0] & 0x1F;
				firstMb = (int32)br.UE();
				sliceType = (int32)br.UE();
				st = sliceType % 5;
				isI = (st == 2);
				isP = (st == 0);
				isB = (st == 1);
				isInter = isP || isB; // slices a compensation de mouvement (listes de refs)
				if (!isI && !isInter) // seules I / P / B gerees (firstMb : verifie par l'appelant)
					return false;
				if (isInter && numRefs <= 0) // P/B sans reference
					return false;
				// ⚠️ Les B ne sont decodees qu'en CABAC (les B CAVLC tomberaient dans le chemin P de la
				// branche `else if (isI) ... else <P>` et sortiraient des pixels FAUX au lieu d'un echec).
				if (isB && pps.entropyCodingMode != 1)
					return false;
				br.UE();									 // pps_id
				frameNum = (int32)br.U(sps.log2MaxFrameNum); // frame_num
				if (nalType == 5)
					br.UE(); // idr_pic_id
				// ── POC (§8.2.1.1, pic_order_cnt_type 0) ─────────────────────────────────
				// L'etat requis (prevPicOrderCntMsb/Lsb) est celui de l'IMAGE DE REFERENCE PRECEDENTE en
				// ordre de decodage — c'est exactement refs[0] (le DPB est trie plus recent d'abord), donc
				// la derivation reste SANS ETAT tant que l'appelant n'insere que les references dans le DPB.
				pocLsb = 0;
				pocMsb = 0;
				poc = 0;
				if (sps.pocType == 0) {
					pocLsb = (int32)br.U(sps.log2MaxPocLsb); // pic_order_cnt_lsb
					if (pps.bottomFieldPocPresent)
						br.SE(); // delta_pic_order_cnt_bottom (frame coding : ignore)
					const int32 maxPocLsb = 1 << sps.log2MaxPocLsb;
					int32 prevMsb = 0, prevLsb = 0;
					if (nalType != 5 && numRefs > 0 && refs && refs[0]) {
						prevMsb = refs[0]->pocMsb;
						prevLsb = refs[0]->pocLsb;
					}
					if (pocLsb < prevLsb && (prevLsb - pocLsb) >= (maxPocLsb / 2))
						pocMsb = prevMsb + maxPocLsb;
					else if (pocLsb > prevLsb && (pocLsb - prevLsb) > (maxPocLsb / 2))
						pocMsb = prevMsb - maxPocLsb;
					else
						pocMsb = prevMsb;
					poc = pocMsb + pocLsb;
				} else if (sps.pocType == 2) {
					// §8.2.1.3 : POC = 2*(FrameNumOffset + frame_num), -1 si l'image n'est pas une
					// reference. x264 choisit ce type en BASELINE (sans B, ordre decodage == affichage).
					// FrameNumOffset absorbe le rebouclage de frame_num ; on le transporte dans pocMsb.
					const int32 maxFrameNum = 1 << sps.log2MaxFrameNum;
					int32 frameNumOffset = 0;
					if (nalType != 5 && numRefs > 0 && refs && refs[0])
						frameNumOffset =
							(refs[0]->frameNum > frameNum) ? refs[0]->pocMsb + maxFrameNum : refs[0]->pocMsb;
					pocMsb = frameNumOffset; // ce que l'image SUIVANTE devra reprendre
					pocLsb = 0;
					poc = 2 * (frameNumOffset + frameNum) - ((nalRefIdc != 0) ? 0 : 1);
				} else if (sps.pocType == 1) {
					if (!sps.deltaPocAlwaysZero) {
						br.SE();
						br.SE();
					}
					// ⚠️ Type 1 NON derive : il exige les champs de cycle du SPS (offset_for_ref_frame[]…)
					// que l'on ne parse pas. Approximation valable tant que decodage == affichage (pas de B).
					// Aucun encodeur courant ne l'emet (x264 : type 0 avec B, type 2 en baseline).
					poc = 2 * frameNum;
					pocMsb = 0;
					pocLsb = 0;
				}
				if (pps.redundantPicCntPresent)
					br.UE();
				// ref_pic_list_modification (§7.3.3.1) : operations de reordonnancement de RefPicList0.
				// x264 s'en sert en profil Main avec weightp=2 (le DEFAUT) pour placer une copie ponderee
				// d'une reference dans la liste -> sans l'appliquer on compenserait la MAUVAISE image.
				// (struct ListMod : déclarée plus haut, avant readHeader.)
				listMods.Clear();
				hasLongTerm = false;
				// direct_spatial_mv_pred_flag (B uniquement) : 1 = Direct SPATIAL (le defaut x264), 0 = temporel.
				directSpatial = 1;
				if (isB) {
					directSpatial = (int32)br.U1();
					// Le Direct SPATIAL seul est implemente (defaut x264) ; le temporel exigerait la mise
					// a l'echelle des MV de la co-localisee par les distances POC.
					if (!directSpatial)
						return false;
				}
				listMods1.Clear();							  // reordonnancement de RefPicList1 (B)
				numRefActive = pps.numRefIdxL0DefaultActive;  // num_ref_idx_l0_active effectif
				numRefActive1 = pps.numRefIdxL1DefaultActive; // num_ref_idx_l1_active effectif (B)
				if (isInter) {
					if (br.U1()) {						   // num_ref_idx_active_override_flag
						numRefActive = (int32)br.UE() + 1; // num_ref_idx_l0_active_minus1 + 1
						if (isB)
							numRefActive1 = (int32)br.UE() + 1; // num_ref_idx_l1_active_minus1 + 1
					}
					// ref_pic_list_modification_flag_l0 puis (B) _l1.
					auto readMods = [&](NkVector<ListMod> &dst) {
						if (!br.U1())
							return;
						uint32 idc;
						do {
							idc = br.UE();
							if (idc == 0 || idc == 1) {
								ListMod m;
								m.idc = (int32)idc;
								m.absDiffMinus1 = (int32)br.UE(); // abs_diff_pic_num_minus1
								if (dst.Size() < 32)
									dst.PushBack(m);
							} else if (idc == 2) {
								br.UE(); // long_term_pic_num : references long terme non gerees
								hasLongTerm = true;
							}
						} while (idc != 3 && !br.Eof());
					};
					readMods(listMods);
					if (isB)
						readMods(listMods1);
				}
				// pred_weight_table() (§7.3.3.2) : presente en P/SP si weighted_pred_flag=1, et en B si
				// weighted_bipred_idc==1 (ponderation EXPLICITE ; l'idc==2 = IMPLICITE ne transmet aucune
				// table, les poids se derivent des distances POC). x264 active weightp PAR DEFAUT en Main
				// -> indispensable des qu'on sort du baseline, sinon tout le reste de l'en-tete est decale.
				wpLumaDenom = 0;
				wpChromaDenom = 0;
				// (tables wpLumaW... : déclarées plus haut, avant readHeader ; [0] = liste L0, [1] = liste L1.)
				useWeighted = (isP && pps.weightedPred != 0) || (isB && pps.weightedBipredIdc == 1);
				useImplicit = (isB && pps.weightedBipredIdc == 2); // defaut x264 (weightb=1)
				for (int32 l = 0; l < 2; ++l)
					for (int32 i = 0; i < 16; ++i) {
						wpLumaW[l][i] = 1;
						wpLumaO[l][i] = 0;
						wpChromaW[l][i][0] = wpChromaW[l][i][1] = 1;
						wpChromaO[l][i][0] = wpChromaO[l][i][1] = 0;
					}
				if (useWeighted) {
					wpLumaDenom = (int32)br.UE();	// luma_log2_weight_denom
					wpChromaDenom = (int32)br.UE(); // chroma_log2_weight_denom (ChromaArrayType != 0)
					if (wpLumaDenom > 7 || wpChromaDenom > 7)
						return false;
					const int32 nLists = isB ? 2 : 1;
					for (int32 l = 0; l < nLists; ++l) {
						const int32 act = (l == 0) ? numRefActive : numRefActive1;
						const int32 nw = act > 16 ? 16 : act;
						for (int32 i = 0; i < 16; ++i) { // defaut si le drapeau est absent : poids neutre
							wpLumaW[l][i] = 1 << wpLumaDenom;
							wpLumaO[l][i] = 0;
							wpChromaW[l][i][0] = wpChromaW[l][i][1] = 1 << wpChromaDenom;
							wpChromaO[l][i][0] = wpChromaO[l][i][1] = 0;
						}
						for (int32 i = 0; i < nw; ++i) {
							if (br.U1()) { // luma_weight_lX_flag
								wpLumaW[l][i] = br.SE();
								wpLumaO[l][i] = br.SE();
							}
							if (br.U1()) { // chroma_weight_lX_flag
								for (int32 j = 0; j < 2; ++j) {
									wpChromaW[l][i][j] = br.SE();
									wpChromaO[l][i][j] = br.SE();
								}
							}
						}
					}
				}
				if (nalRefIdc != 0) {
					if (nalType == 5) {
						br.U1();		  // no_output_of_prior_pics_flag
						br.U1();		  // long_term_reference_flag
					} else if (br.U1()) { // adaptive_ref_pic_marking_mode_flag
						uint32 op;
						do {
							op = br.UE();
							if (op == 1 || op == 3)
								br.UE();
							if (op == 2)
								br.UE();
							if (op == 3 || op == 6)
								br.UE();
							if (op == 4)
								br.UE();
						} while (op != 0 && !br.Eof());
					}
				}
				// cabac_init_idc : present SEULEMENT si CABAC et slice non-I. Selectionne la variante de table
				// d'init des contextes. ⚠️ A lire meme si inutilise, sinon tout le reste de l'en-tete decale.
				cabacInitIdc = 0;
				if (pps.entropyCodingMode == 1 && !isI) {
					cabacInitIdc = (int32)br.UE();
					if (cabacInitIdc < 0 || cabacInitIdc > 2)
						return false;
				}
				qp = pps.picInitQp + br.SE();
				if (qp < 0 || qp > 51)
					return false;
				// deblocking_filter_control (présent dans ce PPS) : idc + offsets, AVANT les données MB.
				disableDeblock = 0;
				alphaOff = 0;
				betaOff = 0;
				if (pps.deblockingControlPresent) {
					disableDeblock = (int32)br.UE(); // disable_deblocking_filter_idc
					if (disableDeblock != 1) {
						alphaOff = br.SE() * 2; // slice_alpha_c0_offset_div2 ×2
						betaOff = br.SE() * 2;	// slice_beta_offset_div2 ×2
					}
				}
				return true;
			}; // fin de readHeader
			if (!readHeader(idrN, idrS))
				return false;
			if (firstMb != 0) // la première tranche ouvre l'image (ordre des tranches arbitraire : non géré)
				return false;

			const int32 mbW = sps.picWidthInMbs;
			const int32 mbH = sps.picHeightInMapUnits; // frame_mbs_only=1
			if (mbW <= 0 || mbH <= 0)
				return false;
			const int32 lumaW = mbW * 16, lumaH = mbH * 16;
			const int32 chromaW = lumaW / 2, chromaH = lumaH / 2;

			out.y.Resize((uint64)lumaW * lumaH);
			out.cb.Resize((uint64)chromaW * chromaH);
			out.cr.Resize((uint64)chromaW * chromaH);
			for (uint64 i = 0; i < out.y.Size(); ++i)
				out.y[i] = 0;
			for (uint64 i = 0; i < out.cb.Size(); ++i) {
				out.cb[i] = 0;
				out.cr[i] = 0;
			}

			const int32 numMb = mbW * mbH;
			const uint64 n4 = (uint64)mbW * 4 * mbH * 4;
			NkVector<int32> lumaNz, cnz0, cnz1, i4mode, mvx4G, mvy4G, ref4G, mvdx4G, mvdy4G;
			NkVector<int32> mvx4G1, mvy4G1, ref4G1, mvdx4G1, mvdy4G1; // grilles de la liste L1 (B)
			NkVector<int32> direct4G; // par 4x4 : 1 si bloc Direct (contexte ref_idx des B)
			NkVector<uint8> shape16;  // par MB : 1 si 16x16 ou intra (granularite du Direct spatial)
			NkVector<uint8> t8x8Grid; // par MB : 1 si transformée 8x8 (règle de déblocage High)
			lumaNz.Resize(n4);
			i4mode.Resize(n4);
			mvx4G.Resize(n4);
			mvy4G.Resize(n4);
			ref4G.Resize(n4);
			mvdx4G.Resize(n4);
			mvdy4G.Resize(n4);
			mvx4G1.Resize(n4);
			mvy4G1.Resize(n4);
			ref4G1.Resize(n4);
			mvdx4G1.Resize(n4);
			mvdy4G1.Resize(n4);
			cnz0.Resize((uint64)mbW * 2 * mbH * 2);
			cnz1.Resize((uint64)mbW * 2 * mbH * 2);
			for (uint64 i = 0; i < n4; ++i) {
				lumaNz[i] = 0;
				i4mode[i] = 2;
				mvx4G[i] = 0;
				mvy4G[i] = 0;
				ref4G[i] = -2; // 4x4 non décodé
				mvdx4G[i] = 0;
				mvdy4G[i] = 0;
				mvx4G1[i] = 0;
				mvy4G1[i] = 0;
				ref4G1[i] = -2;
				mvdx4G1[i] = 0;
				mvdy4G1[i] = 0;
			}
			direct4G.Resize(n4);
			for (uint64 i = 0; i < n4; ++i)
				direct4G[i] = 0;
			for (uint64 i = 0; i < cnz0.Size(); ++i) {
				cnz0[i] = 0;
				cnz1[i] = 0;
			}

			NkDecCtx c;
			c.Y = out.y.Data();
			c.Cb = out.cb.Data();
			c.Cr = out.cr.Data();
			c.lumaW = lumaW;
			c.lumaH = lumaH;
			c.chromaW = chromaW;
			c.chromaH = chromaH;
			c.mbW = mbW;
			c.mbH = mbH;
			c.nzW = mbW * 4;
			c.cnzW = mbW * 2;
			c.lumaNz = lumaNz.Data();
			c.chromaNz0 = cnz0.Data();
			c.chromaNz1 = cnz1.Data();
			c.i4mode = i4mode.Data();
			c.qp = qp;
			c.chromaQpOffset = pps.chromaQpIndexOffset;
			c.transform8x8Mode = pps.transform8x8Mode;
			c.directInference = sps.directInference;
			c.qpprimeBypass = sps.qpprimeBypass;
			// Lossless (§8.5.15) : seul le chemin CABAC gère le bypass — CAVLC+bypass = échec propre
			// plutôt qu'un décodage silencieusement faux.
			if (sps.qpprimeBypass && pps.entropyCodingMode == 0)
				return false;
			// Scaling matrices effectives (§8.5.9) : celles du PPS si présentes, sinon celles du SPS,
			// sinon listes PLATES (pointeurs nuls -> chemin de déquantification prouvé, inchangé).
			{
				const NkH264ScalingLists *eff =
					pps.scaling.present ? &pps.scaling : (sps.scaling.present ? &sps.scaling : nullptr);
				if (eff) {
					for (int32 i = 0; i < 6; ++i)
						c.wsl4[i] = eff->w4[i];
					c.wsl8[0] = eff->w8[0];
					c.wsl8[1] = eff->w8[1];
				}
			}
			// Grilles de mouvement : une par liste (L0 pour les P et les B, L1 pour les B seules).
			c.L[0].mvx4 = mvx4G.Data();
			c.L[0].mvy4 = mvy4G.Data();
			c.L[0].ref4 = ref4G.Data();
			shape16.Resize((uint64)(mbW * mbH));
			for (uint64 i = 0; i < shape16.Size(); ++i)
				shape16[i] = 1; // defaut : intra / 16x16
			c.mb16x16OrIntra = shape16.Data();
			t8x8Grid.Resize((uint64)(mbW * mbH));
			for (uint64 i = 0; i < t8x8Grid.Size(); ++i)
				t8x8Grid[i] = 0; // defaut : transformée 4x4
			c.transform8x8Mb = t8x8Grid.Data();
			c.L[0].mvdx4 = mvdx4G.Data();
			c.L[0].mvdy4 = mvdy4G.Data();
			c.L[1].mvx4 = mvx4G1.Data();
			c.L[1].mvy4 = mvy4G1.Data();
			c.L[1].ref4 = ref4G1.Data();
			c.L[1].mvdx4 = mvdx4G1.Data();
			c.L[1].mvdy4 = mvdy4G1.Data();
			c.direct4 = direct4G.Data();
			// (10/12/2026) Ce qui dépend de l'EN-TÊTE DE TRANCHE (QP, pondération, listes de
			// références) est posé par prepareSlice, rappelée pour chaque tranche suivante : le code est
			// celui d'avant, enveloppé tel quel.
			auto prepareSlice = [&]() -> bool {
				c.qp = qp;
				c.weightedPred = useWeighted ? 1 : 0;
				c.lumaLog2Denom = wpLumaDenom;
				c.chromaLog2Denom = wpChromaDenom;
				for (int32 l = 0; l < 2; ++l)
					for (int32 i = 0; i < 16; ++i) {
						c.L[l].lumaWeight[i] = wpLumaW[l][i];
						c.L[l].lumaOffset[i] = wpLumaO[l][i];
						for (int32 j = 0; j < 2; ++j) {
							c.L[l].chromaWeight[i][j] = wpChromaW[l][i][j];
							c.L[l].chromaOffset[i][j] = wpChromaO[l][i][j];
						}
					}
				if (isInter) {
					if (numRefs <= 0)
						return false; // référence incompatible
					if (hasLongTerm)
						return false; // references long terme non gerees
					const int32 nUse = numRefs > 16 ? 16 : numRefs;
					for (int32 i = 0; i < nUse; ++i) {
						const NkH264Frame *r = refs[i];
						if (!r || r->lumaW != lumaW || r->lumaH != lumaH)
							return false; // reference incompatible
					}
					const int32 maxPicNum = 1 << sps.log2MaxFrameNum;
					const int32 kNoPic = -1000000;
					int32 dpbPn[16]; // PicNum = FrameNumWrap (§8.2.4.1)
					for (int32 i = 0; i < nUse; ++i)
						dpbPn[i] = (refs[i]->frameNum > frameNum) ? refs[i]->frameNum - maxPicNum : refs[i]->frameNum;

					// ── Ordre initial (§8.2.4.2) : indices dans refs[] ───────────────────
					int32 init[2][16];
					int32 nInit[2] = {0, 0};
					if (isP) {
						// §8.2.4.2.1 : PicNum decroissant = l'ordre du DPB (plus recente d'abord).
						for (int32 i = 0; i < nUse; ++i)
							init[0][nInit[0]++] = i;
					} else {
						// §8.2.4.2.3 : ce sont les POC qui ordonnent (pas les PicNum). L0 = images du
						// PASSE par POC DECROISSANT puis du FUTUR par POC CROISSANT ; L1 = l'inverse.
						int32 past[16], nPast = 0, futu[16], nFutu = 0;
						for (int32 i = 0; i < nUse; ++i) {
							if (refs[i]->poc < poc)
								past[nPast++] = i;
							else if (refs[i]->poc > poc)
								futu[nFutu++] = i;
						}
						for (int32 a = 1; a < nPast; ++a) { // tri par insertion, POC decroissant
							const int32 v = past[a];
							int32 b = a - 1;
							while (b >= 0 && refs[past[b]]->poc < refs[v]->poc) {
								past[b + 1] = past[b];
								--b;
							}
							past[b + 1] = v;
						}
						for (int32 a = 1; a < nFutu; ++a) { // tri par insertion, POC croissant
							const int32 v = futu[a];
							int32 b = a - 1;
							while (b >= 0 && refs[futu[b]]->poc > refs[v]->poc) {
								futu[b + 1] = futu[b];
								--b;
							}
							futu[b + 1] = v;
						}
						for (int32 i = 0; i < nPast; ++i)
							init[0][nInit[0]++] = past[i];
						for (int32 i = 0; i < nFutu; ++i)
							init[0][nInit[0]++] = futu[i];
						for (int32 i = 0; i < nFutu; ++i)
							init[1][nInit[1]++] = futu[i];
						for (int32 i = 0; i < nPast; ++i)
							init[1][nInit[1]++] = past[i];
						// §8.2.4.2.3 : si les deux listes sont IDENTIQUES et de longueur > 1, echanger
						// les deux premieres entrees de L1 (sans quoi L0 et L1 prediraient a l'identique).
						if (nInit[0] == nInit[1] && nInit[1] > 1) {
							bool same = true;
							for (int32 i = 0; i < nInit[0]; ++i)
								if (init[0][i] != init[1][i]) {
									same = false;
									break;
								}
							if (same) {
								const int32 t = init[1][0];
								init[1][0] = init[1][1];
								init[1][1] = t;
							}
						}
					}

					// ── Reordonnancement (§8.2.4.3.1) + troncature, pour UNE liste ───────
					// L'image est prise dans le DPB, inseree en refIdx apres decalage a droite, puis la
					// compaction retire ses AUTRES copies a partir de refIdx (les entrees deja placees
					// avant refIdx sont donc protegees : c'est ainsi qu'une meme image peut figurer
					// DEUX FOIS dans la liste — exactement ce que fait x264 en weightp=2, via un
					// abs_diff_pic_num == MaxPicNum qui reboucle sur la meme image).
					auto buildList = [&](int32 li, const NkVector<ListMod> &mods, int32 nActive) -> bool {
						// La liste de travail va jusqu'a l'indice nAct INCLUS (le §8.2.4.3.1 manipule
						// num_ref_idx_active+1 entrees avant troncature).
						const int32 nAct = (nActive < 1) ? 1 : (nActive > 16 ? 16 : nActive);
						const uint8 *ly[18], *lcb[18], *lcr[18];
						int32 lpn[18], lpoc[18];
						for (int32 i = 0; i <= nAct + 1; ++i) {
							if (i < nInit[li]) {
								const NkH264Frame *r = refs[init[li][i]];
								ly[i] = r->y.Data();
								lcb[i] = r->cb.Data();
								lcr[i] = r->cr.Data();
								lpn[i] = dpbPn[init[li][i]];
								lpoc[i] = r->poc;
							} else {
								ly[i] = lcb[i] = lcr[i] = nullptr;
								lpn[i] = kNoPic;
								lpoc[i] = 0;
							}
						}
						int32 refIdx = 0, picNumPred = frameNum;
						for (uint64 m = 0; m < mods.Size(); ++m) {
							const int32 absDiff = mods[m].absDiffMinus1 + 1;
							int32 noWrap;
							if (mods[m].idc == 0) {
								noWrap = picNumPred - absDiff;
								if (noWrap < 0)
									noWrap += maxPicNum;
							} else {
								noWrap = picNumPred + absDiff;
								if (noWrap >= maxPicNum)
									noWrap -= maxPicNum;
							}
							picNumPred = noWrap;
							const int32 picNum = (noWrap > frameNum) ? noWrap - maxPicNum : noWrap;
							int32 src = -1;
							for (int32 j = 0; j < nUse; ++j)
								if (dpbPn[j] == picNum) {
									src = j;
									break;
								}
							if (src < 0 || refIdx > nAct)
								return false; // reference absente du DPB / flux invalide
							const uint8 *sy = refs[src]->y.Data();
							const uint8 *scb = refs[src]->cb.Data();
							const uint8 *scr = refs[src]->cr.Data();
							for (int32 cIdx = nAct; cIdx > refIdx; --cIdx) {
								ly[cIdx] = ly[cIdx - 1];
								lcb[cIdx] = lcb[cIdx - 1];
								lcr[cIdx] = lcr[cIdx - 1];
								lpn[cIdx] = lpn[cIdx - 1];
								lpoc[cIdx] = lpoc[cIdx - 1];
							}
							ly[refIdx] = sy;
							lcb[refIdx] = scb;
							lcr[refIdx] = scr;
							lpn[refIdx] = picNum;
							lpoc[refIdx] = refs[src]->poc;
							++refIdx;
							int32 nIdx = refIdx;
							for (int32 cIdx = refIdx; cIdx <= nAct; ++cIdx) {
								if (lpn[cIdx] != picNum) {
									ly[nIdx] = ly[cIdx];
									lcb[nIdx] = lcb[cIdx];
									lcr[nIdx] = lcr[cIdx];
									lpn[nIdx] = lpn[cIdx];
									lpoc[nIdx] = lpoc[cIdx];
									++nIdx;
								}
							}
						}
						// Sans reordonnancement la liste initiale suffit : on garde alors ses entrees.
						const int32 nFinal = mods.Size() > 0 ? nAct : (nAct < nInit[li] ? nAct : nInit[li]);
						for (int32 i = 0; i < nFinal; ++i) {
							if (!ly[i])
								return false; // entree "aucune image de reference" : flux invalide
							c.L[li].y[i] = ly[i];
							c.L[li].cb[i] = lcb[i];
							c.L[li].cr[i] = lcr[i];
							c.L[li].poc[i] = lpoc[i];
						}
						c.L[li].numRefs = nFinal;
						c.L[li].numRefActive = nFinal;
						return nFinal > 0;
					};
					if (!buildList(0, listMods, numRefActive))
						return false;
					if (isB && !buildList(1, listMods1, numRefActive1))
						return false;
					// ── Image CO-LOCALISEE = RefPicList1[0] (§8.4.1.2) ───────────────────
					// Le Direct spatial y teste si le bloc est immobile. On la retrouve par identite de
					// plan (buildList ne garde que des pointeurs) ; il faut aussi son champ de mouvement,
					// donc l'image DOIT l'avoir conserve (mvW correct).
					if (isB) {
						for (int32 i = 0; i < nUse; ++i) {
							if (refs[i]->y.Data() != c.L[1].y[0])
								continue;
							if (refs[i]->mvW != c.nzW || refs[i]->mvL0Ref.Size() == 0)
								break; // mouvement absent/incompatible -> pas de col_zero
							c.colL0x = refs[i]->mvL0x.Data();
							c.colL0y = refs[i]->mvL0y.Data();
							c.colL0Ref = refs[i]->mvL0Ref.Data();
							c.colL1x = refs[i]->mvL1x.Data();
							c.colL1y = refs[i]->mvL1y.Data();
							c.colL1Ref = refs[i]->mvL1Ref.Data();
							if (refs[i]->mb16x16OrIntra.Size() == (uint64)(mbW * mbH))
								c.col16x16OrIntra = refs[i]->mb16x16OrIntra.Data();
							break;
						}
					}

					// ── Poids IMPLICITES des B (§8.4.2.3.1, weighted_bipred_idc == 2) ────
					// Aucune table n'est transmise : les poids se derivent des distances POC entre
					// l'image courante et les deux references. denom = 5, offsets nuls.
					c.biPredMode = useWeighted ? 1 : (useImplicit ? 2 : 0);
					if (useImplicit) {
						// Cas degenere : une seule ref de chaque cote, exactement symetriques autour de
						// l'image courante -> poids 32/32 = simple moyenne, on n'active pas la ponderation.
						if (c.L[0].numRefs == 1 && c.L[1].numRefs == 1 && c.L[0].poc[0] + c.L[1].poc[0] == 2 * poc) {
							c.biPredMode = 0;
						} else {
							c.lumaLog2Denom = 5;
							c.chromaLog2Denom = 5;
							for (int32 r0 = 0; r0 < 16; ++r0)
								for (int32 r1 = 0; r1 < 16; ++r1) {
									int32 w = 32; // defaut : moyenne
									if (r0 < c.L[0].numRefs && r1 < c.L[1].numRefs) {
										const int32 poc0 = c.L[0].poc[r0], poc1 = c.L[1].poc[r1];
										const int32 td = ClampI8(poc1 - poc0);
										if (td != 0) {
											const int32 tb = ClampI8(poc - poc0);
											const int32 ad = td < 0 ? -td : td;
											const int32 tx = (16384 + (ad >> 1)) / td;
											const int32 dsf = (tb * tx + 32) >> 8;
											if (dsf >= -64 && dsf <= 128)
												w = 64 - dsf; // w0 ; w1 = 64 - w0 = dsf
										}
									}
									c.implicitW0[r0][r1] = w;
								}
						}
					}
				}
				return true;
			}; // fin de prepareSlice
			if (!prepareSlice())
				return false;

			NkVector<int32> mbQp;
			mbQp.Resize((uint64)numMb);
			// (10/12/2026) Tranche de chaque MB (-1 : pas décodé) et, par tranche, les réglages
			// du déblocage {idc, alphaOff, betaOff}. Le chemin CAVLC s'en sert (voisins, déblocage) ; le
			// CABAC garde mbSlice nul (première tranche seule, comme avant).
			NkVector<int32> mbSlice, sliceDb;
			mbSlice.Resize((uint64)numMb);
			for (uint64 i = 0; i < mbSlice.Size(); ++i)
				mbSlice[i] = -1;
			sliceDb.PushBack(disableDeblock);
			sliceDb.PushBack(alphaOff);
			sliceDb.PushBack(betaOff);
			if (pps.entropyCodingMode == 1) {
				// ── CABAC (profils Main/High) — I, P et B ─────────────────────────────
				// ETAT : I et P BIT-EXACTS vs la reference (P : 96/96 combinaisons aux reglages
				// x264 Main PAR DEFAUT). Les B (Direct spatial) sont NEUVES et pas encore validees.
				const usize byteStart = (br.pos + 7) / 8; // cabac_alignment_one_bit -> octet
				NkCabacMb cab;
				cab.InitSlice(mbW, mbH, c.qp, isI, cabacInitIdc);
				cab.e.InitEngine(rbsp.Data(), (usize)rbsp.Size(), byteStart);
				int32 mbAddr = 0;
				while (mbAddr < numMb) {
					const int32 mbX = mbAddr % mbW, mbY = mbAddr / mbW;
					const int32 mbIdx = mbY * mbW + mbX;
					bool pcmMb = false; // I_PCM : QP de déblocage = 0 (c.qp, lui, reste inchangé)
					if (isB) {
						// B_Skip = B_Direct_16x16 sans residu ; sinon mb_type B (ou intra).
						if (DecodeMbSkipBCabac(cab, mbX, mbY)) {
							if (!DecodeMbCabacB(c, cab, mbX, mbY, 0, true))
								return false;
						} else {
							bool intraInB = false;
							const int32 mbTypeB = DecodeMbTypeBCabac(cab, mbX, mbY, intraInB);
							if (!intraInB) {
								if (!DecodeMbCabacB(c, cab, mbX, mbY, mbTypeB, false))
									return false;
							} else {
								// MB intra dans une B : aucune des deux listes n'est utilisee.
								ClearMvdGrid(c, c.L[0], mbX, mbY);
								ClearMvdGrid(c, c.L[1], mbX, mbY);
								for (int32 y = 0; y < 4; ++y)
									for (int32 x = 0; x < 4; ++x) {
										const int32 gi = (mbY * 4 + y) * c.nzW + (mbX * 4 + x);
										c.L[0].ref4[gi] = -1;
										c.L[1].ref4[gi] = -1;
									}
								if (mbTypeB == 0) {
									if (!DecodeMbCabacINxN(c, cab, mbX, mbY))
										return false;
								} else if (mbTypeB <= 24) {
									if (!DecodeMbCabacI16x16(c, cab, mbX, mbY, mbTypeB))
										return false;
								} else { // I_PCM
									if (!DecodeMbCabacIPcm(c, cab, mbX, mbY))
										return false;
									pcmMb = true;
								}
								cab.mbSkipMb[(uint64)mbIdx] = 0;
								cab.mbDirectMb[(uint64)mbIdx] = 0;
								c.mb16x16OrIntra[mbIdx] = 1; // intra
							}
						}
						mbQp[(uint64)mbAddr] = pcmMb ? 0 : c.qp;
						++mbAddr;
						if (cab.Terminate()) // end_of_slice_flag
							break;
						continue;
					}
					if (isP && DecodeMbSkipCabac(cab, mbX, mbY)) {
						// P_Skip : aucun residu, MV predite. Les grilles voisines passent a "vide".
						DecodeMbSkip(c, mbX, mbY);
						cab.mbTypeClass[(uint64)mbIdx] = 1;
						cab.cbpLumaMb[(uint64)mbIdx] = 0;
						cab.cbpChromaMb[(uint64)mbIdx] = 0;
						cab.chromaModeMb[(uint64)mbIdx] = 0;
						cab.lumaDcCodedMb[(uint64)mbIdx] = 0;
						cab.chromaDcCodedMb[(uint64)mbIdx] = 0;
						cab.mbSkipMb[(uint64)mbIdx] = 1;
						cab.prevQpDeltaNonZero = 0;
						ClearMvdGrid(c, c.L[0], mbX, mbY);
						for (int32 y = 0; y < 4; ++y)
							for (int32 x = 0; x < 4; ++x)
								c.lumaNz[(mbY * 4 + y) * c.nzW + (mbX * 4 + x)] = 0;
						for (int32 y = 0; y < 2; ++y)
							for (int32 x = 0; x < 2; ++x) {
								c.chromaNz0[(mbY * 2 + y) * c.cnzW + (mbX * 2 + x)] = 0;
								c.chromaNz1[(mbY * 2 + y) * c.cnzW + (mbX * 2 + x)] = 0;
							}
					} else {
						bool intraInP = false;
						const int32 mbType =
							isP ? DecodeMbTypePCabac(cab, intraInP) : DecodeMbTypeICabac(cab, mbX, mbY);
						if (isP && !intraInP) {
							if (!DecodeMbCabacP(c, cab, mbX, mbY, mbType))
								return false;
						} else {
							// MB intra (I-slice, ou intra a l'interieur d'une P-slice).
							if (isP) {
								ClearMvdGrid(c, c.L[0], mbX, mbY);
								for (int32 y = 0; y < 4; ++y)
									for (int32 x = 0; x < 4; ++x)
										c.L[0].ref4[(mbY * 4 + y) * c.nzW + (mbX * 4 + x)] = -1; // intra
							}
							if (mbType == 0) {
								if (!DecodeMbCabacINxN(c, cab, mbX, mbY))
									return false;
							} else if (mbType <= 24) {
								if (!DecodeMbCabacI16x16(c, cab, mbX, mbY, mbType))
									return false;
							} else { // I_PCM
								if (!DecodeMbCabacIPcm(c, cab, mbX, mbY))
									return false;
								pcmMb = true;
							}
							cab.mbSkipMb[(uint64)mbIdx] = 0;
						}
					}
					mbQp[(uint64)mbAddr] = pcmMb ? 0 : c.qp;
					++mbAddr;
					if (cab.Terminate()) // end_of_slice_flag
						break;
				}
			} else {
				// ── CAVLC : TOUTES les tranches de l'image (10/12/2026) ─────────────────
				// Chaque tranche commence à SON first_mb_in_slice et s'arrête à la fin de ses données
				// (more_rbsp_data, §7.3.4) ; avant, la première tranche était lue jusqu'à numMb et lisait
				// des zéros au-delà de sa fin. Les MB jamais décodés gardent un QP sain pour le déblocage.
				for (uint64 i = 0; i < mbQp.Size(); ++i)
					mbQp[i] = qp;
				c.mbSlice = mbSlice.Data();
				const int32 frameNum0 = frameNum;
				for (uint64 t = 0; t < sliceNals.Size(); ++t) {
					if (t > 0 && sBenchMutation == 1) // contre-épreuve h264-premiere-tranche : l'ancien défaut
						break;
					if (t > 0) {
						const NkH264Nal &nt = nals[sliceNals[t]];
						if (!readHeader(annexB + nt.offset, nt.size))
							return false;
						// Une tranche d'une AUTRE image, ou qui recouvre une tranche déjà lue : flux non géré.
						if (frameNum != frameNum0 || firstMb <= 0 || firstMb >= numMb || mbSlice[(uint64)firstMb] != -1)
							return false;
						if (!prepareSlice())
							return false;
						sliceDb.PushBack(disableDeblock);
						sliceDb.PushBack(alphaOff);
						sliceDb.PushBack(betaOff);
					}
					c.curSlice = (int32)t;
					if (isI) {
						for (int32 mbAddr = firstMb; mbAddr < numMb; ++mbAddr) {
							const int32 mbX = mbAddr % mbW, mbY = mbAddr / mbW;
							mbSlice[(uint64)mbAddr] = c.curSlice; // avant le décodage : ses propres blocs sont « là »
							const uint32 mbType = br.UE();
							if (mbType == 0) {
								if (!DecodeMbI4x4(c, br, mbX, mbY))
									return false;
							} else if (mbType <= 24) {
								if (!DecodeMbI16x16(c, br, mbX, mbY, (int32)mbType))
									return false;
							} else {
								return false; // I_PCM
							}
							mbQp[(uint64)mbAddr] = c.qp;
							if (!br.MoreRbspData()) // fin de la tranche
								break;
						}
					} else { // P-slice : mb_skip_run + P_L0_16x16 / intra
						int32 mbAddr = firstMb;
						while (mbAddr < numMb) {
							uint32 skipRun = br.UE();
							for (uint32 s = 0; s < skipRun && mbAddr < numMb; ++s) {
								mbSlice[(uint64)mbAddr] = c.curSlice;
								DecodeMbSkip(c, mbAddr % mbW, mbAddr / mbW);
								mbQp[(uint64)mbAddr] = c.qp;
								++mbAddr;
							}
							if (mbAddr >= numMb)
								break;
							if (skipRun > 0 && !br.MoreRbspData()) // la tranche finit sur des P_Skip
								break;
							const int32 mbX = mbAddr % mbW, mbY = mbAddr / mbW;
							mbSlice[(uint64)mbAddr] = c.curSlice;
							const uint32 mbType = br.UE();
							if (mbType <= 4) { // P_16x16(0)/16x8(1)/8x16(2)/8x8(3)/8x8ref0(4)
								if (!DecodeMbInterP(c, br, mbX, mbY, (int32)mbType))
									return false;
							} else { // intra dans une P-slice : I mb_type = mbType-5
								const int32 iType = (int32)mbType - 5;
								if (iType == 0) {
									if (!DecodeMbI4x4(c, br, mbX, mbY))
										return false;
								} else if (iType <= 24) {
									if (!DecodeMbI16x16(c, br, mbX, mbY, iType))
										return false;
								} else {
									return false; // I_PCM
								}
								// MB intra -> ref4 = -1 (voisin non disponible pour la prédiction de MV)
								const int32 bx0 = mbX * 4, by0 = mbY * 4;
								for (int32 by = by0; by < by0 + 4; ++by)
									for (int32 bx = bx0; bx < bx0 + 4; ++bx)
										c.L[0].ref4[by * c.nzW + bx] = -1;
							}
							mbQp[(uint64)mbAddr] = c.qp;
							++mbAddr;
							if (!br.MoreRbspData()) // fin de la tranche
								break;
						}
					}
				}
			}

			// Déblocage en boucle (§8.7), intra ET inter (bS par segment 4x4).
			// (10/12/2026) Avant : « if (disableDeblock != 1) » sur la seule première tranche. Désormais on
			// filtre si UNE tranche le demande ; Deblock applique les réglages de chacune (CAVLC) ou les
			// réglages uniques (CABAC : mbSlice nul, sliceDb n'a qu'une tranche).
			bool doFilter = false;
			for (uint64 s = 0; s < sliceDb.Size(); s += 3)
				if (sliceDb[s] != 1)
					doFilter = true;
			if (doFilter)
				Deblock(c, mbQp.Data(), alphaOff, betaOff, isB, c.mbSlice ? mbSlice.Data() : nullptr,
						c.mbSlice ? sliceDb.Data() : nullptr);
			out.fullRange = sps.fullRange; // (10/12/2026) la conversion en RGB du lecteur en dépend
			out.matrixCoeffs = sps.matrixCoeffs;

			out.lumaW = lumaW;
			out.lumaH = lumaH;
			out.chromaW = chromaW;
			out.chromaH = chromaH;
			out.cropW = sps.width;
			out.cropH = sps.height;
			out.frameNum = frameNum; // identifie cette image comme reference (PicNum) pour les P suivantes
			out.poc = poc;			 // ordre d'affichage + ordonnancement des listes L0/L1 des B
			out.pocLsb = pocLsb;
			out.pocMsb = pocMsb;
			out.isReference = (nalRefIdc != 0); // sinon : ne PAS inserer dans le DPB
			// Conserve le champ de mouvement : une B ultérieure lira celui de sa co-localisée
			// (RefPicList1[0]) pour son Direct spatial (§8.4.1.2.2).
			out.mvW = mbW * 4;
			out.mvH = mbH * 4;
			out.mb16x16OrIntra.Resize((uint64)(mbW * mbH));
			for (uint64 i = 0; i < out.mb16x16OrIntra.Size(); ++i)
				out.mb16x16OrIntra[i] = shape16[i];
			out.mvL0x.Resize(n4);
			out.mvL0y.Resize(n4);
			out.mvL0Ref.Resize(n4);
			out.mvL1x.Resize(n4);
			out.mvL1y.Resize(n4);
			out.mvL1Ref.Resize(n4);
			for (uint64 i = 0; i < n4; ++i) {
				out.mvL0x[i] = mvx4G[i];
				out.mvL0y[i] = mvy4G[i];
				out.mvL0Ref[i] = (ref4G[i] < 0) ? -1 : ref4G[i]; // -2 (non decode) et -1 (intra) -> -1
				out.mvL1x[i] = mvx4G1[i];
				out.mvL1y[i] = mvy4G1[i];
				out.mvL1Ref[i] = (ref4G1[i] < 0) ? -1 : ref4G1[i];
			}
			return true;
		}

	} // namespace media
} // namespace nkentseu
