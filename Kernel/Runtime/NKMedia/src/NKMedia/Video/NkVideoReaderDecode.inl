/**
 * @file NkVideoReaderDecode.inl
 * @brief NkVideoReader::Impl::Decode : décode l'image demandée en RGBA, selon le dorsal et le codec (suite
 *        d'images, MJPEG, H.264, HEVC, VP8, VP9, AV1, MPEG-2, Theora, image brute).
 * @note Morceau de NkVideoReader.cpp (découpé le 30/12/2026), inclus à sa place DANS la structure
 *       NkVideoReader::Impl (fonction membre) ; il ne se compile pas seul et ne s'inclut nulle part ailleurs.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

				// Décode l'image `index` en RGBA dans `out`.
				bool Decode(int32 index, NkVideoFrame &out) {
					if (backend == NkBackend::NK_Backend_Sequence) {
						if (index < 0 || index >= (int32)seqPaths.Size())
							return false;
						return LoadImageFile(seqPaths[(uint64)index].CStr(), index, out);
					}

					// ── MPEG-2 : toutes les images sont DÉJÀ décodées (ordre d'affichage,
					// FinishMpeg2Es) — il ne reste que la conversion YUV -> RGBA. Accès
					// direct par index : Seek O(1), pas de contrainte de séquentialité.
					// (Placé AVANT le garde-fou `frames[]` : ce codec ne remplit pas la
					// table des FrameRef, comme le chemin NK_Backend_Sequence.)
					if (codec == NkCodec::NK_Codec_MPEG2) {
						if (index < 0 || index >= (int32)mpeg2Frames.Size())
							return false;
						const NkMpeg2Frame &f = mpeg2Frames[(uint64)index];
						const int32 w = f.width, h = f.height;
						const int32 cw = f.dispChromaW, chh = f.dispChromaH;
						if (w <= 0 || h <= 0 || cw <= 0 || chh <= 0)
							return false;
						// YUV -> RGBA (BT.601 limited-range, chroma nearest) — même conversion
						// que les chemins H264/VP8/VP9/HEVC. Décalages chroma dérivés des dims
						// d'affichage (4:2:0 : les deux axes ; 4:2:2 : horizontal seulement).
						const int32 sx = (cw < w) ? 1 : 0, sy = (chh < h) ? 1 : 0;
						out.width = w;
						out.height = h;
						out.rgba.Resize((uint64)w * (uint64)h * 4u);
						uint8 *o = out.rgba.Data();
						for (int32 y = 0; y < h; ++y)
							for (int32 x = 0; x < w; ++x) {
								const int32 Y = f.y[(usize)y * (usize)f.lumaW + (usize)x];
								const int32 U = f.cb[(usize)(y >> sy) * (usize)f.chromaW + (usize)(x >> sx)];
								const int32 V = f.cr[(usize)(y >> sy) * (usize)f.chromaW + (usize)(x >> sx)];
								const int32 C = Y - 16, D = U - 128, E = V - 128;
								auto cl = [](int32 v) -> uint8 {
									// Borne entre 0 et 255.
									return (uint8)(v < 0 ? 0 : (v > 255 ? 255 : v));
								};
								const usize oi = ((usize)y * (usize)w + (usize)x) * 4;
								o[oi + 0] = cl((298 * C + 409 * E + 128) >> 8);
								o[oi + 1] = cl((298 * C - 100 * D - 208 * E + 128) >> 8);
								o[oi + 2] = cl((298 * C + 516 * D + 128) >> 8);
								o[oi + 3] = 255;
							}
						out.index = index;
						return true;
					}

					// ── Theora : décodage strictement séquentiel via NkTheoraDecoder (pas de
					// B : ordre décodage == ordre affichage). Saut en AVANT : décoder en
					// jetant les images intermédiaires. Retour ARRIÈRE : ré-Open (reset
					// complet de l'état golden/previous du décodeur, qui ne sait pas
					// repartir d'une image arbitraire) puis redécodage depuis le début.
					// (Placé AVANT le garde-fou `frames[]`, comme MPEG-2.)
					if (codec == NkCodec::NK_Codec_Theora) {
						if (index < 0 || index >= info.frameCount)
							return false;
						if (index != theoraNextIndex) {
							if (index < theoraNextIndex) {
								if (!theoraDec.Open(bytes.Data(), (usize)bytes.Size()))
									return false;
								theoraNextIndex = 0;
							}
							NkTheoraFrame skipf;
							while (theoraNextIndex < index) {
								if (!theoraDec.DecodeNextFrame(skipf))
									return false;
								++theoraNextIndex;
							}
						}
						NkTheoraFrame f;
						if (!theoraDec.DecodeNextFrame(f))
							return false;
						++theoraNextIndex;
						const int32 w = f.width, h = f.height;
						const int32 cw = f.chromaWidth, chh = f.chromaHeight;
						if (w <= 0 || h <= 0 || cw <= 0 || chh <= 0)
							return false;
						// YUV -> RGBA (BT.601 limited-range, chroma nearest) — même conversion
						// que les autres codecs. Plans rognés à la picture region, stride = dims
						// affichées. Décalages chroma dérivés (gère 4:2:0 / 4:2:2 / 4:4:4).
						const int32 sx = (cw < w) ? 1 : 0, sy = (chh < h) ? 1 : 0;
						out.width = w;
						out.height = h;
						out.rgba.Resize((uint64)w * (uint64)h * 4u);
						uint8 *o = out.rgba.Data();
						for (int32 y = 0; y < h; ++y)
							for (int32 x = 0; x < w; ++x) {
								const int32 Y = f.y[(usize)y * (usize)w + (usize)x];
								const int32 U = f.cb[(usize)(y >> sy) * (usize)cw + (usize)(x >> sx)];
								const int32 V = f.cr[(usize)(y >> sy) * (usize)cw + (usize)(x >> sx)];
								const int32 C = Y - 16, D = U - 128, E = V - 128;
								auto cl = [](int32 v) -> uint8 {
									// Borne entre 0 et 255.
									return (uint8)(v < 0 ? 0 : (v > 255 ? 255 : v));
								};
								const usize oi = ((usize)y * (usize)w + (usize)x) * 4;
								o[oi + 0] = cl((298 * C + 409 * E + 128) >> 8);
								o[oi + 1] = cl((298 * C - 100 * D - 208 * E + 128) >> 8);
								o[oi + 2] = cl((298 * C + 516 * D + 128) >> 8);
								o[oi + 3] = 255;
							}
						out.index = index;
						return true;
					}

					if (index < 0 || index >= (int32)frames.Size())
						return false;
					const NkFrameRef &fr = frames[(uint64)index];
					const uint8 *src = bytes.Data() + fr.offset;

					if (codec == NkCodec::NK_Codec_MJPEG) {
						NkImage img = NkJPEGCodec::Decode(src, fr.size);
						if (!img.IsValid())
							return false;
						const int32 w = img.Width(), h = img.Height(), ch = img.Channels();
						const uint8 *px = img.Pixels();
						if (w <= 0 || h <= 0 || !px) {
							return false;
						}
						out.width = w;
						out.height = h;
						out.rgba.Resize((uint64)w * (uint64)h * 4u);
						uint8 *o = out.rgba.Data();
						for (int32 i = 0; i < w * h; ++i) {
							const uint8 *s = px + (usize)i * (usize)ch;
							o[i * 4 + 0] = s[0];
							o[i * 4 + 1] = (ch >= 2) ? s[1] : s[0];
							o[i * 4 + 2] = (ch >= 3) ? s[2] : s[0];
							o[i * 4 + 3] = (ch >= 4) ? s[3] : 255;
						}
						out.index = index;
						return true;
					}

					if (codec == NkCodec::NK_Codec_Raw_RGB) {
						// DIB bottom-up, BGR(A), lignes alignées sur 4 octets.
						const int32 w = info.width, h = info.height;
						const int32 bpp = bitCount / 8;
						if (bpp < 3)
							return false;
						const int32 rowSize = ((w * bpp + 3) / 4) * 4;
						if (fr.size < (usize)rowSize * (usize)h)
							return false;
						out.width = w;
						out.height = h;
						out.rgba.Resize((uint64)w * (uint64)h * 4u);
						uint8 *o = out.rgba.Data();
						for (int32 y = 0; y < h; ++y) {
							const uint8 *row = src + (usize)(h - 1 - y) * (usize)rowSize; // bottom-up
							for (int32 x = 0; x < w; ++x) {
								const uint8 *s = row + (usize)x * (usize)bpp;
								o[(y * w + x) * 4 + 0] = s[2]; // R (BGR)
								o[(y * w + x) * 4 + 1] = s[1]; // G
								o[(y * w + x) * 4 + 2] = s[0]; // B
								o[(y * w + x) * 4 + 3] = (bpp >= 4) ? s[3] : 255;
							}
						}
						out.index = index;
						return true;
					}

					if (codec == NkCodec::NK_Codec_H264) {
						// Deux conventions selon le conteneur : MOV/WebM stockent SPS/PPS HORS BANDE
						// (avcC/CodecPrivate) et les échantillons en AVCC longueur-préfixé -> il faut
						// construire l'Annex-B (start codes + SPS/PPS + NAL). TS assemble DÉJÀ un
						// Annex-B complet et autonome par image dans ParseTs (SPS/PPS EN BANDE comme
						// tout flux broadcast) -> `frames[i]` est directement utilisable telle quelle.
						NkVector<nk_uint8> ab; // MOV/WebM seulement (TS n'en a pas besoin)
						const uint8 *annexB;
						usize annexBSize;
						bool isIdr = false;
						if (backend == NkBackend::NK_Backend_TS) {
							annexB = src;
							annexBSize = fr.size;
							NkVector<NkH264Nal> nals;
							NkH264Decoder::SplitNalsAnnexB(annexB, annexBSize, nals);
							for (uint64 i = 0; i < nals.Size(); ++i)
								if (nals[i].type == 5) {
									isIdr = true;
									break;
								}
						} else {
							if (h264Sps.Size() == 0 || h264Pps.Size() == 0)
								return false;
							auto sc = [&]() {
								ab.PushBack(0);
								ab.PushBack(0);
								ab.PushBack(0);
								ab.PushBack(1);
							};
							sc();
							for (uint64 i = 0; i < h264Sps.Size(); ++i)
								ab.PushBack(h264Sps[i]);
							sc();
							for (uint64 i = 0; i < h264Pps.Size(); ++i)
								ab.PushBack(h264Pps[i]);
							const usize n = fr.size;
							usize p = 0;
							while (p + (usize)nalLenSize <= n) {
								uint32 len = 0;
								for (int32 i = 0; i < nalLenSize; ++i)
									len = (len << 8) | src[p + i];
								p += (usize)nalLenSize;
								if (p + len > n)
									break;
								if (len > 0 && (src[p] & 0x1F) == 5)
									isIdr = true; // NAL de type 5 = slice IDR (début de GOP)
								sc();
								for (uint32 i = 0; i < len; ++i)
									ab.PushBack(src[p + i]);
								p += len;
							}
							annexB = ab.Data();
							annexBSize = ab.Size();
						}
						lastIsIdr = isIdr;

						// Décodage séquentiel MULTI-RÉFÉRENCE : RefPicList0 = les dernières frames décodées
						// (h264Dpb[0] = la plus récente). Si on saute (non séquentiel), on repart d'une IDR.
						// ⚠️ Un IDR VIDE le DPB : les images du GOP précédent ne sont plus des références
						// (sinon les P/B du nouveau GOP prédiraient depuis de mauvaises images).
						const bool sequential = (index == h264PrevIndex + 1 && h264PrevIndex >= 0);
						if (!sequential || isIdr)
							h264Dpb.Clear();
						NkVector<const NkH264Frame *> refs;
						for (uint64 k = 0; k < h264Dpb.Size(); ++k)
							refs.PushBack(&h264Dpb[k]);
						NkH264Frame f;
						if (!NkH264Decoder::DecodeFrame(annexB, annexBSize, refs.Data(), (int32)refs.Size(), f))
							return false; // IDR requise en tête / cas non géré
						lastPoc = f.poc;  // pour le réordonnancement d'affichage
						h264PrevIndex = index;

						// YUV 4:2:0 -> RGBA (BT.601 limited-range, chroma nearest). Fait AVANT le
						// stockage DPB ci-dessous (qui DEPLACE f) : lit encore f.y/f.cb/f.cr valides ici.
						// MULTITHREAD par BANDES de lignes (entrée lecture seule, lignes de sortie
						// disjointes → bit-exact et déterministe, cf. chemin HEVC).
						const int32 w = f.cropW, h = f.cropH;
						out.width = w;
						out.height = h;
						out.rgba.Resize((uint64)w * (uint64)h * 4u);
						uint8 *o = out.rgba.Data();
						{
							const int32 convThreads = NkHevcDecoder::GetThreadCount();
							const int32 bandRows = 64;
							const int32 nBands = (h + bandRows - 1) / bandRows;
							const NkH264Frame &ff = f;
							// (10/12/2026) La PLAGE vient du SPS (VUI video_full_range_flag) :
							// pleine plage (NkH264Encoder, JPEG) = Y tel quel, coefficients 1,402 / 0,344 /
							// 0,714 / 1,772 ; sinon plage limitée comme avant. Lire nos mp4 en plage limitée
							// assombrissait tout (fond 20,23,31 relu 3,9,16). La matrice reste BT.601 (la BT.709
							// signalée par certains flux n'est pas encore suivie : ff.matrixCoeffs la porte).
							// (Contre-épreuve h264-plage-limitee : sBenchMutation == 2 fait ignorer la VUI.)
							// (14/12/2026, unkeny-video, V1) LA MATRICE AUSSI vient du flux (VUI matrix_coefficients :
							// BT.709 pour la vidéo de Rihen) : CoefsDe / YuvToRgba, en tête de fichier. Les
							// coefficients BT.601 de la table sont ceux d'ici : nos mp4 (BT.601 pleine plage,
							// matrix_coefficients 6) sortent au bit près comme avant. Contre-épreuves :
							// NkVideoReader::sColorsMutation == 1 force le BT.601, == 2 la plage limitée.
							const bool fullRange = ff.fullRange != 0 && NkH264Decoder::sBenchMutation != 2 &&
												   NkVideoReader::sColorsMutation != 2;
							const NkYuvMatrix matrix = NkVideoReader::sColorsMutation == 1
														 ? NkYuvMatrix::NK_YuvMatrix_BT601
														 : MatrixFromH264(ff.matrixCoeffs);
							const NkCoefsYuv &coefs = CoefsDe(matrix, fullRange);
							info.matrix = MatrixName(MatrixFromH264(ff.matrixCoeffs));
							info.fullRange = ff.fullRange != 0;
							ReaderParallelRun(nBands, convThreads, [&](int32 b) {
								const int32 y0 = b * bandRows;
								const int32 y1 = (y0 + bandRows < h) ? y0 + bandRows : h;
								for (int32 y = y0; y < y1; ++y)
									for (int32 x = 0; x < w; ++x) {
										const int32 Y = ff.y[(usize)y * ff.lumaW + x];
										const int32 U = ff.cb[(usize)(y / 2) * ff.chromaW + (x / 2)];
										const int32 V = ff.cr[(usize)(y / 2) * ff.chromaW + (x / 2)];
										YuvToRgba(coefs, Y, U, V, o + ((usize)y * (usize)w + (usize)x) * 4);
										// Avant le 14/12 (V1), BT.601 en dur ; gardé pour mémoire (la table rend les
										// mêmes entiers pour BT.601) : C = Y - 16, D = U - 128, E = V - 128 ; pleine
										// plage : R = (256 Y + 359 E + 128) >> 8, G = (256 Y - 88 D - 183 E + 128) >>
										// 8, B = (256 Y + 454 D + 128) >> 8 ; plage limitée : R = (298 C + 409 E + 128)
										// >> 8, G = (298 C - 100 D - 208 E + 128) >> 8, B = (298 C + 516 D + 128) >> 8.
									}
							});
						}
						// ⚠️ SEULES les images de RÉFÉRENCE entrent dans le DPB (nal_ref_idc != 0).
						// Une B non-référencée ne doit PAS y figurer (sinon l'état POC / le mouvement
						// co-localisé de la frame suivante serait faussé).
						// PERF : DEPLACE (traits::NkMove) au lieu de COPIER f + les ~15 anciennes entrées
						// -> évite de dupliquer les plans pixel (y/cb/cr) + les grilles de mouvement de
						// CHAQUE image du DPB à CHAQUE frame décodée. Coût mesuré avant fix : ~80ms/frame
						// et CROISSANT avec le nombre de frames (heap churn ~380 Ko x jusqu'à 16 entrées,
						// DEUX FOIS -- une fois en construisant newDpb, une fois en l'assignant), largement
						// dominant devant le décodage H264 lui-même (~5-6ms/frame) : ~5x de débit gagné sur
						// un vrai film (mesuré). f n'est plus utilisée après ce point (YUV extrait ci-dessus).
						if (f.isReference) {
							NkVector<NkH264Frame> newDpb;
							newDpb.PushBack(traits::NkMove(f));
							for (uint64 k = 0; k < h264Dpb.Size() && k < 15; ++k)
								newDpb.PushBack(traits::NkMove(h264Dpb[k]));
							h264Dpb = traits::NkMove(newDpb);
						}

						out.index = index;
						return true;
					}

					if (codec == NkCodec::NK_Codec_VP8) {
						if (index < 0 || index >= (int32)vp8DisplayBlocks.Size())
							return false;
						// Séquentiel : décoder les blocs depuis le dernier affiché (les altref
						// invisibles intermédiaires mettent à jour les références). Saut : on
						// repart de la dernière image CLÉ affichée <= index (l'état inter
						// dépend de toute la chaîne depuis la clé).
						int32 startDisplay = vp8PrevIndex + 1;
						if (index != vp8PrevIndex + 1) {
							int32 kf = index;
							while (kf > 0 && !vp8Keyframe[(uint64)kf])
								kf = kf - 1;
							startDisplay = kf;
							vp8State = NkVp8DecoderState(); // repart d'un état vierge
						}
						const int32 firstBlock =
							(startDisplay > 0) ? vp8DisplayBlocks[(uint64)(startDisplay - 1)] + 1 : 0;
						NkVp8Image img;
						for (int32 b = firstBlock; b <= vp8DisplayBlocks[(uint64)index]; ++b) {
							if (!NkVp8DecodeFrame(vp8State, bytes.Data() + frames[(uint64)b].offset,
												  frames[(uint64)b].size, img))
								return false;
						}
						vp8PrevIndex = index;

						// YUV 4:2:0 -> RGBA (BT.601 limited-range, chroma nearest) — même
						// conversion que le chemin H264.
						const int32 w = img.width, h = img.height;
						out.width = w;
						out.height = h;
						out.rgba.Resize((uint64)w * (uint64)h * 4u);
						uint8 *o = out.rgba.Data();
						for (int32 y = 0; y < h; ++y)
							for (int32 x = 0; x < w; ++x) {
								const int32 Y = img.Y()[(int64)y * img.yStride + x];
								const int32 U = img.U()[(int64)(y / 2) * img.uvStride + (x / 2)];
								const int32 V = img.V()[(int64)(y / 2) * img.uvStride + (x / 2)];
								const int32 C = Y - 16, D = U - 128, E = V - 128;
								auto cl = [](int32 v) -> uint8 {
									// Borne entre 0 et 255.
									return (uint8)(v < 0 ? 0 : (v > 255 ? 255 : v));
								};
								const usize oi = ((usize)y * (usize)w + (usize)x) * 4;
								o[oi + 0] = cl((298 * C + 409 * E + 128) >> 8);
								o[oi + 1] = cl((298 * C - 100 * D - 208 * E + 128) >> 8);
								o[oi + 2] = cl((298 * C + 516 * D + 128) >> 8);
								o[oi + 3] = 255;
							}
						out.index = index;
						return true;
					}

					if (codec == NkCodec::NK_Codec_VP9) {
						if (index < 0 || index >= (int32)vp9DisplayUnits.Size())
							return false;
						// Séquentiel : continuer juste après la dernière sous-trame AFFICHÉE
						// décodée (les altref invisibles/masquées intermédiaires mettent à
						// jour les références). Saut : repartir de la dernière sous-trame
						// CLÉ/intra-only <= la cible (état inter dépendant de toute la
						// chaîne) — reset complet de l'état persistant (entropie, DPB 8
						// slots, éligibilité use_prev_frame_mvs).
						int32 startUnit;
						if (index == vp9PrevIndex + 1 && vp9PrevIndex >= 0) {
							startUnit = vp9DisplayUnits[(uint64)vp9PrevIndex] + 1;
						} else {
							const int32 targetForReset = vp9DisplayUnits[(uint64)index];
							int32 kf = 0;
							for (int32 u = 0; u <= targetForReset; ++u)
								if (vp9Units[(uint64)u].isKeyOrIntraOnly)
									kf = u;
							startUnit = kf;
							vp9Entropy = NkVp9EntropyState();
							for (int32 s = 0; s < 8; ++s)
								vp9SlotValid[s] = false;
							vp9PrevEligibleBase = false;
							vp9MvGrid.Resize(0);
						}
						const int32 targetUnit = vp9DisplayUnits[(uint64)index];
						NkVp9Image img;
						for (int32 u = startUnit; u <= targetUnit; ++u) {
							const Vp9Unit &vu = vp9Units[(uint64)u];
							if (vu.showExistingFrame) {
								// Réaffiche un slot déjà décodé : PAS de nouvelle décode, et
								// n'affecte ni l'éligibilité use_prev_frame_mvs ni les slots
								// (vp9_decoder.c : last_show_frame/swap sautés si
								// show_existing_frame).
								if (vu.frameToShowMapIdx < 0 || vu.frameToShowMapIdx >= 8 ||
									!vp9SlotValid[vu.frameToShowMapIdx])
									return false;
								img = vp9RefSlots[vu.frameToShowMapIdx];
								continue;
							}
							const uint8 *fdata = bytes.Data() + frames[(uint64)vu.blockIdx].offset + vu.subOffset;
							const usize fsize = vu.subSize;
							NkVp9Image decoded;
							bool ok;
							if (vu.isKeyOrIntraOnly) {
								ok = NkVp9Decoder::DecodeKeyFrame(fdata, fsize, decoded, vp9Entropy);
							} else {
								const NkVp9Image *refs[3];
								bool refsOk = true;
								for (int32 i = 0; i < 3; ++i) {
									const int32 slot = vu.refFrameIdx[i];
									if (slot < 0 || slot >= 8 || !vp9SlotValid[slot]) {
										refsOk = false;
										break;
									}
									refs[i] = &vp9RefSlots[slot];
								}
								if (!refsOk)
									return false;
								const bool eligible = vp9PrevEligibleBase && !vu.errorResilient &&
													  vu.width == vp9PrevWidth && vu.height == vp9PrevHeight;
								NkVector<NkVp9MvRef> nextMvGrid;
								ok = NkVp9Decoder::DecodeInterFrame(fdata, fsize, refs, decoded, vp9Entropy, nullptr,
																	true, eligible,
																	eligible ? vp9MvGrid.Data() : nullptr, &nextMvGrid);
								if (ok)
									vp9MvGrid = traits::NkMove(nextMvGrid);
							}
							if (!ok)
								return false;
							img = decoded; // copie pour affichage AVANT le déplacement ci-dessous
							int32 lastSlot = -1;
							for (int32 s = 0; s < 8; ++s)
								if (vu.refreshFrameFlags & (1u << s))
									lastSlot = s;
							for (int32 s = 0; s < 8; ++s) {
								if (vu.refreshFrameFlags & (1u << s)) {
									vp9RefSlots[s] = (s == lastSlot) ? traits::NkMove(decoded) : decoded;
									vp9SlotValid[s] = true;
								}
							}
							// use_prev_frame_mvs (dec_api) exige aussi que la trame précédente ait
							// été AFFICHÉE (cm->last_show_frame) — une altref invisible casse
							// l'éligibilité de la trame qui la suit (piège déjà rencontré et
							// documenté dans le harnais --vp9multi de NkVideoReadTest).
							vp9PrevEligibleBase = !vu.isKeyOrIntraOnly && vu.showFrame;
							vp9PrevWidth = vu.width;
							vp9PrevHeight = vu.height;
						}
						vp9PrevIndex = index;

						const int32 w = img.width, h = img.height;
						if (w <= 0 || h <= 0)
							return false;
						// (14/12/2026, unkeny-video, V1) YUV 4:2:0 -> RGBA avec la MATRICE ET LA PLAGE de la sous-trame
						// (color_config de la dernière clé ou intra-only : Vp9ScanUnits), chroma au plus proche.
						// Avant : BT.601 plage limitée en dur, sur un seul fil ; les VP9 du navigateur (BT.709 pleine
						// plage) sortaient le rouge 200,40,40 en 195,10,29 et le gris 24 en 9. Maintenant par BANDES
						// de lignes comme H.264 (lignes de sortie disjointes : bit-exact, déterministe).
						// Contre-épreuves : sColorsMutation == 1 force le BT.601, == 2 la plage limitée.
						out.width = w;
						out.height = h;
						out.rgba.Resize((uint64)w * (uint64)h * 4u);
						uint8 *o = out.rgba.Data();
						{
							const Vp9Unit &uc = vp9Units[(uint64)targetUnit];
							const bool fullRange = uc.colorRangeFull && NkVideoReader::sColorsMutation != 2;
							const NkYuvMatrix matrix = NkVideoReader::sColorsMutation == 1 ? NkYuvMatrix::NK_YuvMatrix_BT601
																						 : MatrixFromVp9(uc.colorSpace);
							const NkCoefsYuv &coefs = CoefsDe(matrix, fullRange);
							info.matrix = MatrixName(MatrixFromVp9(uc.colorSpace));
							info.fullRange = uc.colorRangeFull;
							const int32 convThreads = NkHevcDecoder::GetThreadCount();
							const int32 bandRows = 64;
							const int32 nBands = (h + bandRows - 1) / bandRows;
							const NkVp9Image &im = img;
							ReaderParallelRun(nBands, convThreads, [&](int32 b) {
								const int32 y0 = b * bandRows;
								const int32 y1 = (y0 + bandRows < h) ? y0 + bandRows : h;
								for (int32 y = y0; y < y1; ++y) {
									const nk_uint8 *ly = im.y.Data() + (usize)y * (usize)im.yStride;
									const nk_uint8 *lu = im.u.Data() + (usize)(y >> 1) * (usize)im.uvStride;
									const nk_uint8 *lv = im.v.Data() + (usize)(y >> 1) * (usize)im.uvStride;
									uint8 *lo = o + (usize)y * (usize)w * 4u;
									for (int32 x = 0; x < w; ++x)
										YuvToRgba(coefs, ly[x], lu[x >> 1], lv[x >> 1], lo + (usize)x * 4u);
								}
							});
						}
						// Avant le 14/12 (V1), gardé pour mémoire (un seul fil, BT.601 plage limitée en dur) :
						// for (int32 y = 0; y < h; ++y)
						// for (int32 x = 0; x < w; ++x) {
						// const int32 Y = img.y.Data()[(usize)y * (usize)img.yStride + (usize)x];
						// const int32 U =
						// img.u.Data()[(usize)(y >> 1) * (usize)img.uvStride + (usize)(x >> 1)];
						// const int32 V =
						// img.v.Data()[(usize)(y >> 1) * (usize)img.uvStride + (usize)(x >> 1)];
						// const int32 C = Y - 16, D = U - 128, E = V - 128;
						// auto cl = [](int32 v) -> uint8 {
						// return (uint8)(v < 0 ? 0 : (v > 255 ? 255 : v));
						// };
						// const usize oi = ((usize)y * (usize)w + (usize)x) * 4;
						// o[oi + 0] = cl((298 * C + 409 * E + 128) >> 8);
						// o[oi + 1] = cl((298 * C - 100 * D - 208 * E + 128) >> 8);
						// o[oi + 2] = cl((298 * C + 516 * D + 128) >> 8);
						// o[oi + 3] = 255;
						// }
						out.index = index;
						return true;
					}

					if (codec == NkCodec::NK_Codec_AV1) {
						if (index < 0 || index >= (int32)av1DisplayTu.Size())
							return false;
						// Séquentiel : continuer à consommer les images en attente / passer
						// les TU suivantes au StreamDecoder (qui décode aussi les trames
						// cachées altref et gère show_existing_frame — sortie en ordre
						// d'affichage). Saut : repartir du dernier point d'accès aléatoire
						// (TU débutant par une KEY affichée) <= la cible, avec reset COMPLET
						// du décodeur de flux (DPB 8 slots + CDF persistantes) et rejeu des
						// OBUs de config hors-bande (av1C, WebM/MP4).
						const bool sequential = (index == av1PrevIndex + 1 && av1PrevIndex >= 0 && av1Dec != nullptr);
						if (!sequential) {
							int32 kf = index;
							while (kf > 0 && !av1Keyframe[(uint64)kf])
								--kf;
							if (!Av1ResetDecoder())
								return false;
							if (av1Keyframe[(uint64)kf]) {
								av1NextTu = av1DisplayTu[(uint64)kf];
								av1OutBase = kf; // la clé est la 1re image affichée de sa TU
							} else {
								// Pas de point d'accès <= cible (flux ne débutant pas par une
								// KEY affichée) : redécoder depuis la toute 1re TU.
								av1NextTu = 0;
								av1OutBase = 0;
							}
						}
						for (;;) {
							// Jeter les images en attente AVANT la cible (saut en avant).
							while (av1PendingPos < av1Pending.Size() && av1OutBase < index) {
								++av1PendingPos;
								++av1OutBase;
							}
							if (av1PendingPos < av1Pending.Size())
								break; // av1OutBase == index : l'image cible est en tête
							av1Pending.Clear();
							av1PendingPos = 0;
							if (av1NextTu >= (int32)frames.Size())
								return false;
							if (!av1Dec->DecodeTemporalUnit(bytes.Data() + frames[(uint64)av1NextTu].offset,
															frames[(uint64)av1NextTu].size, av1Pending))
								return false;
							++av1NextTu;
						}
						const NkAv1Image &img = av1Pending[av1PendingPos];
						const int32 w = img.width, h = img.height;
						if (w <= 0 || h <= 0)
							return false;
						// YUV 4:2:0 -> RGBA (BT.601 limited-range, chroma nearest) — même
						// conversion que les chemins H264/VP8/VP9/HEVC.
						out.width = w;
						out.height = h;
						out.rgba.Resize((uint64)w * (uint64)h * 4u);
						uint8 *o = out.rgba.Data();
						for (int32 y = 0; y < h; ++y)
							for (int32 x = 0; x < w; ++x) {
								const int32 Y = img.y.Data()[(usize)y * (usize)img.yStride + (usize)x];
								const int32 U = img.u.Data()[(usize)(y >> 1) * (usize)img.uvStride + (usize)(x >> 1)];
								const int32 V = img.v.Data()[(usize)(y >> 1) * (usize)img.uvStride + (usize)(x >> 1)];
								const int32 C = Y - 16, D = U - 128, E = V - 128;
								auto cl = [](int32 v) -> uint8 {
									// Borne entre 0 et 255.
									return (uint8)(v < 0 ? 0 : (v > 255 ? 255 : v));
								};
								const usize oi = ((usize)y * (usize)w + (usize)x) * 4;
								o[oi + 0] = cl((298 * C + 409 * E + 128) >> 8);
								o[oi + 1] = cl((298 * C - 100 * D - 208 * E + 128) >> 8);
								o[oi + 2] = cl((298 * C + 516 * D + 128) >> 8);
								o[oi + 3] = 255;
							}
						++av1PendingPos;
						++av1OutBase;
						if (av1PendingPos >= av1Pending.Size()) {
							av1Pending.Clear();
							av1PendingPos = 0;
						}
						av1PrevIndex = index;
						out.index = index;
						return true;
					}

					if (codec == NkCodec::NK_Codec_HEVC) {
						// `frames[index]` = NAL de slice VCL (en-tête 2 octets inclus). Le décodeur
						// ne stocke aucun DPB : on résout les références (POC->pointeur) dans
						// `hevcDpb`. POC/type sont PRÉCALCULÉS (HevcBuildPocTables). Appelé en
						// ORDRE DE DÉCODAGE (ordre bitstream) par ReadFrame -> `hevcDpb` évolue
						// correctement (comme le DPB H.264).
						const uint8 *nalPtr = bytes.Data() + fr.offset;
						const usize nalSize = fr.size;
						const int32 nalType = (nalPtr[0] >> 1) & 0x3F;
						NkHevcSliceHeader sh;
						if (!NkHevcDecoder::ParseSliceHeader(nalPtr, nalSize, hevcSps, hevcPps, sh))
							return false;
						const int32 poc = hevcPoc[(uint64)index];
						NkHevcFrame frame;
						frame.poc = poc; // lu par DecodeSliceP/B (curPoc AMVP) : posé AVANT l'appel
						NkHevcSliceDataStats ds;
						bool decOk = false;
						if (sh.sliceType == NK_HevcSliceType_I) {
							decOk = NkHevcDecoder::DecodeSliceIntra(nalPtr, nalSize, hevcSps, hevcPps, sh, frame, ds);
						} else {
							const bool isB = (sh.sliceType == NK_HevcSliceType_B);
							NkHevcRefPicLists rpl;
							NkHevcDecoder::BuildRefPicLists(sh.rps, poc, sh.numRefIdxL0Active, sh.numRefIdxL1Active,
															isB, rpl);
							if (rpl.numL0 < sh.numRefIdxL0Active || (isB && rpl.numL1 < sh.numRefIdxL1Active))
								return false;
							const NkHevcFrame *refsL0[16];
							const NkHevcFrame *refsL1[16];
							for (int32 r = 0; r < sh.numRefIdxL0Active; ++r) {
								refsL0[r] = HevcFindByPoc(rpl.l0[r]);
								if (!refsL0[r])
									return false;
							}
							if (isB)
								for (int32 r = 0; r < sh.numRefIdxL1Active; ++r) {
									refsL1[r] = HevcFindByPoc(rpl.l1[r]);
									if (!refsL1[r])
										return false;
								}
							decOk = isB ? NkHevcDecoder::DecodeSliceB(nalPtr, nalSize, hevcSps, hevcPps, sh, refsL0,
																	  sh.numRefIdxL0Active, refsL1,
																	  sh.numRefIdxL1Active, frame, ds)
										: NkHevcDecoder::DecodeSliceP(nalPtr, nalSize, hevcSps, hevcPps, sh, refsL0,
																	  sh.numRefIdxL0Active, frame, ds);
						}
						if (!decOk)
							return false;

						// YUV 4:2:0 (uint16, 8 bits) -> RGBA (BT.601 limited-range, chroma nearest)
						// — même conversion que les chemins H264/VP8/VP9. Fait AVANT le stockage
						// DPB ci-dessous (qui DÉPLACE `frame`), lit encore frame.y/cb/cr valides ici.
						// MULTITHREAD par BANDES de lignes (entrée lecture seule, lignes de sortie
						// disjointes → bit-exact et déterministe quel que soit l'ordonnancement).
						const int32 w = frame.cropW, h = frame.cropH;
						out.width = w;
						out.height = h;
						out.rgba.Resize((uint64)w * (uint64)h * 4u);
						uint8 *o = out.rgba.Data();
						{
							const int32 convThreads = NkHevcDecoder::GetThreadCount();
							const int32 bandRows = 64;
							const int32 nBands = (h + bandRows - 1) / bandRows;
							const nk_uint16 *py = frame.y.Data();
							const nk_uint16 *pcb = frame.cb.Data();
							const nk_uint16 *pcr = frame.cr.Data();
							const int32 ls = frame.lumaW, cs = frame.chromaW;
							ReaderParallelRun(nBands, convThreads, [&](int32 b) {
								const int32 y0 = b * bandRows;
								const int32 y1 = (y0 + bandRows < h) ? y0 + bandRows : h;
								for (int32 y = y0; y < y1; ++y)
									for (int32 x = 0; x < w; ++x) {
										const int32 Y = py[(usize)y * (usize)ls + (usize)x];
										const int32 U = pcb[(usize)(y >> 1) * (usize)cs + (usize)(x >> 1)];
										const int32 V = pcr[(usize)(y >> 1) * (usize)cs + (usize)(x >> 1)];
										const int32 C = Y - 16, D = U - 128, E = V - 128;
										auto cl = [](int32 v) -> uint8 {
											return (uint8)(v < 0 ? 0 : (v > 255 ? 255 : v));
										};
										const usize oi = ((usize)y * (usize)w + (usize)x) * 4;
										o[oi + 0] = cl((298 * C + 409 * E + 128) >> 8);
										o[oi + 1] = cl((298 * C - 100 * D - 208 * E + 128) >> 8);
										o[oi + 2] = cl((298 * C + 516 * D + 128) >> 8);
										o[oi + 3] = 255;
									}
							});
						}

						// isReference d'après le type NAL (TRAIL_N/TSA_N/STSA_N/RADL_N/RASL_N =
						// non-référence, jamais gardés au DPB). Éviction DPB par le RPS de la
						// slice courante (§8.3.2 : le RPS énumère l'ENSEMBLE des images à
						// conserver) : on garde les POC listés, on ajoute la courante si ref.
						const bool nonRef = (nalType == NK_HevcNalType_Trail_N || nalType == NK_HevcNalType_Tsa_N ||
											 nalType == NK_HevcNalType_Stsa_N || nalType == NK_HevcNalType_Radl_N ||
											 nalType == NK_HevcNalType_Rasl_N);
						frame.isReference = !nonRef;
						{
							int32 keep[64];
							int32 nk = 0;
							for (int32 k = 0; k < sh.rps.numNegativePics && nk < 64; ++k)
								keep[nk++] = poc + sh.rps.deltaPocS0[k];
							for (int32 k = 0; k < sh.rps.numPositivePics && nk < 64; ++k)
								keep[nk++] = poc + sh.rps.deltaPocS1[k];
							NkVector<NkHevcFrame> nd;
							for (uint64 di = 0; di < hevcDpb.Size(); ++di) {
								bool keepIt = false;
								for (int32 k = 0; k < nk; ++k)
									if (hevcDpb[di].poc == keep[k]) {
										keepIt = true;
										break;
									}
								if (keepIt)
									nd.PushBack(traits::NkMove(hevcDpb[di]));
							}
							hevcDpb = traits::NkMove(nd);
							if (frame.isReference)
								hevcDpb.PushBack(traits::NkMove(frame)); // NkMove : plans+MV LOURDS
						}
						out.index = index;
						return true;
					}

					return false;
				}
