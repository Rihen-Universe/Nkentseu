/**
 * @file NkVideoReaderContainers.inl
 * @brief La lecture des conteneurs par NkVideoReader::Impl : AVI, MOV/MP4, WebM, IVF, flux de transport MPEG,
 *        flux MPEG-2 élémentaire, Ogg, FLV et suites d'images ; chacun remplit info et la liste des images.
 * @note Morceau de NkVideoReader.cpp (découpé le 30/12/2026), inclus à sa place DANS la structure
 *       NkVideoReader::Impl (fonctions membres) ; il ne se compile pas seul et ne s'inclut nulle part ailleurs.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

				// --- Parse AVI : remplit info + frames ---
				bool ParseAvi() {
					const uint8 *d = bytes.Data();
					const usize n = (usize)bytes.Size();
					if (n < 12 || !Tag(d, 'R', 'I', 'F', 'F') || !Tag(d + 8, 'A', 'V', 'I', ' '))
						return false;

					uint32 comp = 0;
					int32 w = 0, h = 0, bc = 24;
					double fps = 0.0;
					bool haveVideoStrf = false;
					char lastStrh[4] = {0, 0, 0, 0};

					// Parcours récursif d'une région [start,end) de chunks RIFF.
					struct Walker {
							const uint8 *d;
							usize n;
							uint32 *comp;
							int32 *w, *h, *bc;
							double *fps;
							bool *haveVideoStrf;
							char *lastStrh;
							NkVector<NkFrameRef> *frames;

							void CollectMovi(usize start, usize end) {
								usize pos = start;
								while (pos + 8 <= end) {
									const uint8 *id = d + pos;
									uint32 sz = RdU32LE(d + pos + 4);
									usize body = pos + 8;
									if (body + sz > end)
										break;
									// image vidéo = '##dc' (compressé) ou '##db' (DIB brut)
									if (id[0] >= '0' && id[0] <= '9' && id[1] >= '0' && id[1] <= '9' && id[2] == 'd' &&
										(id[3] == 'c' || id[3] == 'b') && sz > 0) {
										NkFrameRef fr;
										fr.offset = body;
										fr.size = sz;
										frames->PushBack(fr);
									}
									pos = body + sz;
									pos = (pos + 1) & ~(usize)1;
								}
							}

							void Walk(usize start, usize end) {
								usize pos = start;
								while (pos + 8 <= end) {
									const uint8 *id = d + pos;
									uint32 sz = RdU32LE(d + pos + 4);
									usize body = pos + 8;
									if (body > end)
										break;
									usize avail = (body + sz <= end) ? sz : (end - body);

									if (Tag(id, 'L', 'I', 'S', 'T') && avail >= 4) {
										const uint8 *lt = d + body;
										if (Tag(lt, 'm', 'o', 'v', 'i'))
											CollectMovi(body + 4, body + avail);
										else if (Tag(lt, 'h', 'd', 'r', 'l') || Tag(lt, 's', 't', 'r', 'l'))
											Walk(body + 4, body + avail);
									} else if (Tag(id, 'a', 'v', 'i', 'h') && avail >= 4) {
										uint32 usPerFrame = RdU32LE(d + body);
										if (usPerFrame > 0)
											*fps = 1000000.0 / (double)usPerFrame;
									} else if (Tag(id, 's', 't', 'r', 'h') && avail >= 4) {
										lastStrh[0] = (char)id[0]; // (inutile) ; on lit fccType
										const uint8 *ft = d + body;
										lastStrh[0] = (char)ft[0];
										lastStrh[1] = (char)ft[1];
										lastStrh[2] = (char)ft[2];
										lastStrh[3] = (char)ft[3];
									} else if (Tag(id, 's', 't', 'r', 'f') && !*haveVideoStrf && avail >= 20 &&
											   lastStrh[0] == 'v' && lastStrh[1] == 'i' && lastStrh[2] == 'd' &&
											   lastStrh[3] == 's') {
										// BITMAPINFOHEADER
										*w = RdI32LE(d + body + 4);
										int32 hh = RdI32LE(d + body + 8);
										*h = (hh < 0) ? -hh : hh;
										*bc = (int32)((uint32)d[body + 14] | ((uint32)d[body + 15] << 8));
										*comp = RdU32LE(d + body + 16);
										*haveVideoStrf = true;
									}

									pos = body + sz;
									pos = (pos + 1) & ~(usize)1;
								}
							}
					};

					Walker wk;
					wk.d = d;
					wk.n = n;
					wk.comp = &comp;
					wk.w = &w;
					wk.h = &h;
					wk.bc = &bc;
					wk.fps = &fps;
					wk.haveVideoStrf = &haveVideoStrf;
					wk.lastStrh = lastStrh;
					wk.frames = &frames;
					wk.Walk(12, n);

					if (!haveVideoStrf || w <= 0 || h <= 0 || frames.Size() == 0)
						return false;

					// biCompression : 'MJPG' => MJPEG ; 0 => RGB brut.
					uint8 cb[4] = {(uint8)(comp & 0xFF), (uint8)((comp >> 8) & 0xFF), (uint8)((comp >> 16) & 0xFF),
								   (uint8)((comp >> 24) & 0xFF)};
					if (Tag(cb, 'M', 'J', 'P', 'G') || Tag(cb, 'm', 'j', 'p', 'g')) {
						codec = NkCodec::NK_Codec_MJPEG;
						info.codec = NkString("mjpeg");
					} else if (comp == 0) {
						codec = NkCodec::NK_Codec_Raw_RGB;
						info.codec = NkString("rawrgb");
					} else {
						return false; // codec AVI non géré (ex. autre fourcc)
					}
					bitCount = bc;
					info.width = w;
					info.height = h;
					info.frameCount = (int32)frames.Size();
					info.fps = fps;
					info.container = NkString("avi");
					return true;
				}

				// Trouve le 1er box `t` (4 car) enfant direct dans [s,e). ps/pe = payload.
				static bool Box(const uint8 *d, usize s, usize e, const char *t, usize &ps, usize &pe) {
					usize p = s;
					while (p + 8 <= e) {
						uint64 bsz = RdU32BE(d + p);
						usize hdr = 8;
						if (bsz == 1) {
							if (p + 16 > e)
								break;
							bsz = RdU64BE(d + p + 8);
							hdr = 16;
						} else if (bsz == 0) {
							bsz = (uint64)(e - p);
						}
						if (bsz < hdr || p + (usize)bsz > e)
							break;
						if (Tag(d + p + 4, t[0], t[1], t[2], t[3])) {
							ps = p + hdr;
							pe = p + (usize)bsz;
							return true;
						}
						p += (usize)bsz;
					}
					return false;
				}

				// --- Parse MOV/MP4 (ISOBMFF) : piste vidéo -> table des samples + info ---
				bool ParseMov() {
					const uint8 *d = bytes.Data();
					const usize n = (usize)bytes.Size();
					usize moovS = 0, moovE = 0;
					if (!Box(d, 0, n, "moov", moovS, moovE))
						return false;

					usize stsdS = 0, stsdE = 0, stszS = 0, stszE = 0, stcoS = 0, stcoE = 0, stscS = 0, stscE = 0;
					usize sttsS = 0, sttsE = 0;
					bool co64 = false, found = false;
					uint32 timescale = 0;

					usize p = moovS;
					while (p + 8 <= moovE && !found) {
						uint64 bsz = RdU32BE(d + p);
						usize hdr = 8;
						if (bsz == 1) {
							if (p + 16 > moovE)
								break;
							bsz = RdU64BE(d + p + 8);
							hdr = 16;
						} else if (bsz == 0)
							bsz = (uint64)(moovE - p);
						if (bsz < hdr || p + (usize)bsz > moovE)
							break;
						if (Tag(d + p + 4, 't', 'r', 'a', 'k')) {
							const usize trS = p + hdr, trE = p + (usize)bsz;
							usize mdiaS, mdiaE;
							if (Box(d, trS, trE, "mdia", mdiaS, mdiaE)) {
								usize hS, hE;
								bool isVid = Box(d, mdiaS, mdiaE, "hdlr", hS, hE) && (hE - hS >= 12) &&
											 Tag(d + hS + 8, 'v', 'i', 'd', 'e');
								if (isVid) {
									usize mdhdS, mdhdE;
									if (Box(d, mdiaS, mdiaE, "mdhd", mdhdS, mdhdE)) {
										uint8 ver = d[mdhdS];
										if (ver == 1 && mdhdE - mdhdS >= 28)
											timescale = RdU32BE(d + mdhdS + 20);
										else if (mdhdE - mdhdS >= 16)
											timescale = RdU32BE(d + mdhdS + 12);
									}
									usize minfS, minfE, stblS, stblE;
									if (Box(d, mdiaS, mdiaE, "minf", minfS, minfE) &&
										Box(d, minfS, minfE, "stbl", stblS, stblE)) {
										usize a, b;
										if (Box(d, stblS, stblE, "stsd", a, b)) {
											stsdS = a;
											stsdE = b;
										}
										if (Box(d, stblS, stblE, "stsz", a, b)) {
											stszS = a;
											stszE = b;
										}
										if (Box(d, stblS, stblE, "stco", a, b)) {
											stcoS = a;
											stcoE = b;
											co64 = false;
										} else if (Box(d, stblS, stblE, "co64", a, b)) {
											stcoS = a;
											stcoE = b;
											co64 = true;
										}
										if (Box(d, stblS, stblE, "stsc", a, b)) {
											stscS = a;
											stscE = b;
										}
										if (Box(d, stblS, stblE, "stts", a, b)) {
											sttsS = a;
											sttsE = b;
										}
										found = (stsdS && stszS && stcoS && stscS);
									}
								}
							}
						}
						p += (usize)bsz;
					}
					if (!found)
						return false;

					// stsd -> codec + dimensions (VisualSampleEntry).
					if (stsdE - stsdS < 16)
						return false;
					const usize entS = stsdS + 8; // saute version/flags/entryCount
					if (entS + 36 > stsdE)
						return false;
					const uint8 *etype = d + entS + 4;
					int32 w = (int32)RdU16BE(d + entS + 32);
					int32 h = (int32)RdU16BE(d + entS + 34);
					const bool isMjpeg = Tag(etype, 'm', 'j', 'p', 'a') || Tag(etype, 'j', 'p', 'e', 'g') ||
										 Tag(etype, 'M', 'J', 'P', 'G');
					const bool isAvc = Tag(etype, 'a', 'v', 'c', '1') || Tag(etype, 'a', 'v', 'c', '3');
					const bool isHevc = Tag(etype, 'h', 'v', 'c', '1') || Tag(etype, 'h', 'e', 'v', '1');
					const bool isAv1 = Tag(etype, 'a', 'v', '0', '1');
					if (!isMjpeg && !isAvc && !isHevc && !isAv1)
						return false;

					// H264 : extrait SPS/PPS de la box avcC (enfant de l'entrée avc1, après 78 octets fixes).
					if (isAvc) {
						const uint32 entrySize = RdU32BE(d + entS);
						const usize avc1End = entS + (usize)entrySize;
						usize acS, acE;
						if (entS + 8 + 78 <= avc1End && Box(d, entS + 8 + 78, avc1End, "avcC", acS, acE) &&
							acE - acS >= 7)
							ParseAvcCBytes(d + acS, acE - acS);
					}
					// HEVC : extrait SPS/PPS de la box hvcC (même position que avcC, après 78 octets).
					if (isHevc) {
						const uint32 entrySize = RdU32BE(d + entS);
						const usize hvEnd = entS + (usize)entrySize;
						usize hcS, hcE;
						if (entS + 8 + 78 <= hvEnd && Box(d, entS + 8 + 78, hvEnd, "hvcC", hcS, hcE) && hcE - hcS >= 23)
							ParseHvcCBytes(d + hcS, hcE - hcS);
					}
					// AV1 : OBUs de config de la box av1C (même position ; 4 octets d'en-tête
					// AV1CodecConfigurationRecord puis les OBUs — sequence header). Rejoués au
					// StreamDecoder après chaque reset (cf. Av1ResetDecoder).
					if (isAv1) {
						const uint32 entrySize = RdU32BE(d + entS);
						const usize avEnd = entS + (usize)entrySize;
						usize a1S, a1E;
						if (entS + 8 + 78 <= avEnd && Box(d, entS + 8 + 78, avEnd, "av1C", a1S, a1E) && a1E - a1S > 4)
							for (usize i = a1S + 4; i < a1E; ++i)
								av1ConfigObus.PushBack(d[i]);
					}

					// Assemble la table des samples via stsz + stco/co64 + stsc.
					if (stszE - stszS < 12 || stcoE - stcoS < 8 || stscE - stscS < 8)
						return false;
					const uint32 sampleSize = RdU32BE(d + stszS + 4);
					const uint32 sampleCount = RdU32BE(d + stszS + 8);
					const uint32 chunkCount = RdU32BE(d + stcoS + 4);
					const uint32 stscCount = RdU32BE(d + stscS + 4);
					if (sampleCount == 0 || chunkCount == 0 || stscCount == 0)
						return false;

					auto sizeOf = [&](uint32 i) -> uint32 {
						if (sampleSize)
							return sampleSize;
						const usize off = stszS + 12 + (usize)i * 4;
						return (off + 4 <= stszE) ? RdU32BE(d + off) : 0;
					};
					auto chunkOffset = [&](uint32 c1) -> uint64 { // c1 = index de chunk 1-based
						const usize base = stcoS + 8;
						if (co64) {
							const usize o = base + (usize)(c1 - 1) * 8;
							return (o + 8 <= stcoE) ? RdU64BE(d + o) : 0;
						}
						const usize o = base + (usize)(c1 - 1) * 4;
						return (o + 4 <= stcoE) ? (uint64)RdU32BE(d + o) : 0;
					};

					uint32 sampleIdx = 0;
					for (uint32 e = 0; e < stscCount && sampleIdx < sampleCount; ++e) {
						const usize eo = stscS + 8 + (usize)e * 12;
						if (eo + 12 > stscE)
							break;
						const uint32 firstChunk = RdU32BE(d + eo);
						const uint32 spc = RdU32BE(d + eo + 4);
						const uint32 nextFirst =
							(e + 1 < stscCount && eo + 12 + 12 <= stscE) ? RdU32BE(d + eo + 12) : (chunkCount + 1);
						for (uint32 c = firstChunk; c < nextFirst && sampleIdx < sampleCount; ++c) {
							if (c < 1 || c > chunkCount)
								break;
							uint64 off = chunkOffset(c);
							for (uint32 s = 0; s < spc && sampleIdx < sampleCount; ++s) {
								const uint32 sz = sizeOf(sampleIdx);
								if (off + sz <= (uint64)n && sz > 0) {
									NkFrameRef fr;
									fr.offset = (usize)off;
									fr.size = sz;
									frames.PushBack(fr);
								}
								off += sz;
								++sampleIdx;
							}
						}
					}
					if (frames.Size() == 0)
						return false;

					// fps via stts + timescale.
					double fps = 0.0;
					if (sttsS && timescale > 0 && sttsE - sttsS >= 8) {
						const uint32 nent = RdU32BE(d + sttsS + 4);
						uint64 total = 0, nsamp = 0;
						for (uint32 i = 0; i < nent; ++i) {
							const usize o = sttsS + 8 + (usize)i * 8;
							if (o + 8 > sttsE)
								break;
							const uint32 cnt = RdU32BE(d + o);
							const uint32 dl = RdU32BE(d + o + 4);
							total += (uint64)cnt * (uint64)dl;
							nsamp += cnt;
						}
						if (total > 0)
							fps = (double)timescale * (double)nsamp / (double)total;
					}

					codec = isMjpeg ? NkCodec::NK_Codec_MJPEG
									: (isHevc ? NkCodec::NK_Codec_HEVC
											  : (isAv1 ? NkCodec::NK_Codec_AV1 : NkCodec::NK_Codec_H264));
					info.codec = NkString(isMjpeg ? "mjpeg" : (isHevc ? "hevc" : (isAv1 ? "av1" : "h264")));
					info.container = NkString("mov");
					info.width = w;
					info.height = h;
					info.frameCount = (int32)frames.Size();
					info.fps = fps;
					if (codec == NkCodec::NK_Codec_AV1) {
						// Un sample MP4 = une temporal unit AV1 en OBUs BRUTS (pas de préfixe
						// de longueur façon AVCC ; le TD OBU, retiré au muxage, est de toute
						// façon ignoré par le StreamDecoder). La table stsz/stco/stsc
						// ci-dessus est donc directement la table des TU.
						if (!Av1ScanTus())
							return false;
						info.frameCount = (int32)av1DisplayTu.Size();
						return true;
					}
					if (codec == NkCodec::NK_Codec_HEVC) {
						// `frames[]` = échantillons (AU) : les remplacer par les NAL de slice VCL,
						// puis précalculer POC + clés d'affichage (réordonnancement B).
						if (!hevcHaveSps || !hevcHavePps || !HevcSliceNalsFromSamples())
							return false;
						HevcSetDimsFromSps();
						if (!HevcBuildPocTables())
							return false;
						info.frameCount = (int32)frames.Size();
						return true;
					}
					if (codec == NkCodec::NK_Codec_H264)
						ScanH264Keyframes();
					// Dimensions manquantes + MJPEG : on décode la 1re image pour les obtenir.
					if ((w <= 0 || h <= 0) && codec == NkCodec::NK_Codec_MJPEG) {
						NkVideoFrame f0;
						if (Decode(0, f0)) {
							info.width = f0.width;
							info.height = f0.height;
						}
					}
					return true;
				}

				// --- Parse WebM/Matroska (EBML) : pistes vidéo VP8/VP9/AV1/HEVC/H264 ---
				// Un H264-en-MKV (rips courants) se lit via le décodeur existant, AUCUN changement
				// requis côté décodage (CodecPrivate EBML = mêmes octets que avcC).
				// Scan des blocs VP8 : repère les images AFFICHÉES (`show_frame`) et les clés
				// via le frame tag non compressé de chaque bloc. `frames` reste la liste de
				// TOUS les blocs (altref invisibles comprises, à décoder mais pas afficher).
				bool Vp8ScanBlocks() {
					vp8DisplayBlocks.Clear();
					vp8Keyframe.Clear();
					for (uint64 i = 0; i < frames.Size(); ++i) {
						NkVp8FrameTag tag;
						if (!NkVp8ParseFrameTag(bytes.Data() + frames[i].offset, frames[i].size, tag))
							return false;
						if (tag.showFrame) {
							vp8DisplayBlocks.PushBack((int32)i);
							vp8Keyframe.PushBack(tag.keyFrame);
						}
					}
					return vp8DisplayBlocks.Size() > 0;
				}

				bool ParseWebm() {
					const uint8 *d = bytes.Data();
					const usize n = (usize)bytes.Size();
					NkWebmVideoTrackInfo found;
					WalkWebmTracks(d, 0, n, &found, nullptr, 0);
					if (found.num < 0 || found.codecId.Empty())
						return false;
					const bool isVp8 = found.codecId.Contains("VP8");
					const bool isVp9 = found.codecId.Contains("VP9");
					const bool isAv1 = found.codecId.Contains("AV1"); // CodecID "V_AV1"
					const bool isHevc = found.codecId.Contains("HEVC") || found.codecId.Contains("MPEGH");
					if (!isVp8 && !isVp9 && !isAv1 && !isHevc && !found.codecId.Contains("AVC") &&
						!found.codecId.Contains("MPEG4"))
						return false; // codec sans décodeur -> échec propre
					if (isHevc) {
						if (found.codecPriv.Size() >= 23)
							ParseHvcCBytes(found.codecPriv.Data(), (usize)found.codecPriv.Size());
						// SPS/PPS peuvent aussi arriver en bande (hev1) -> résolus dans
						// HevcSliceNalsFromSamples ci-dessous ; échec propre si toujours absents.
					} else if (isAv1) {
						// CodecPrivate = AV1CodecConfigurationRecord (mêmes octets que la box
						// `av1C` ISOBMFF) : 4 octets d'en-tête puis les OBUs de config
						// (sequence header). Le seq header est aussi en bande sur les flux
						// libaom courants, mais on rejoue TOUJOURS les OBUs hors-bande après
						// chaque reset du StreamDecoder (inoffensif, et couvre les flux qui
						// ne le répètent pas).
						if (found.codecPriv.Size() > 4)
							for (uint64 i = 4; i < found.codecPriv.Size(); ++i)
								av1ConfigObus.PushBack(found.codecPriv[i]);
					} else if (!isVp8 && !isVp9) {
						if (found.codecPriv.Size() < 7)
							return false;
						ParseAvcCBytes(found.codecPriv.Data(), (usize)found.codecPriv.Size());
						if (h264Sps.Size() == 0 || h264Pps.Size() == 0)
							return false;
					}
					NkVector<int64> ts;
					WalkWebmVideoClusters(d, 0, n, found.num, 0, frames, ts, 0);
					if (frames.Size() == 0)
						return false;
					// fps dérivé des horodatages RÉELS des blocs (EBML n'a pas d'équivalent direct à
					// `stts` de l'ISOBMFF) ; repli 25 si dégénéré (un seul paquet, horodatages égaux…).
					double fps = 25.0;
					if (ts.Size() >= 2 && ts[ts.Size() - 1] > ts[0])
						fps = 1000.0 * (double)(ts.Size() - 1) / (double)(ts[ts.Size() - 1] - ts[0]);
					info.container = NkString("webm");
					info.width = found.width;
					info.height = found.height;
					info.fps = fps;
					if (isHevc) {
						codec = NkCodec::NK_Codec_HEVC;
						info.codec = NkString("hevc");
						if (!HevcSliceNalsFromSamples() || !hevcHaveSps || !hevcHavePps)
							return false;
						HevcSetDimsFromSps();
						if (!HevcBuildPocTables())
							return false;
						info.frameCount = (int32)frames.Size();
					} else if (isVp8) {
						codec = NkCodec::NK_Codec_VP8;
						info.codec = NkString("vp8");
						if (!Vp8ScanBlocks())
							return false;
						info.frameCount = (int32)vp8DisplayBlocks.Size();
					} else if (isVp9) {
						codec = NkCodec::NK_Codec_VP9;
						info.codec = NkString("vp9");
						if (!Vp9ScanUnits())
							return false;
						info.frameCount = (int32)vp9DisplayUnits.Size();
					} else if (isAv1) {
						// Un bloc EBML = une temporal unit AV1 (le TD OBU est retiré au
						// muxage, toléré par le StreamDecoder qui l'ignore de toute façon).
						codec = NkCodec::NK_Codec_AV1;
						info.codec = NkString("av1");
						if (!Av1ScanTus())
							return false;
						info.frameCount = (int32)av1DisplayTu.Size();
					} else {
						codec = NkCodec::NK_Codec_H264;
						info.codec = NkString("h264");
						info.frameCount = (int32)frames.Size();
						ScanH264Keyframes();
					}
					return true;
				}

				// --- Parse IVF : conteneur brut minimal (DKIF) — VP8 (VP80), VP9 (VP90), AV1 (AV01) ---
				bool ParseIvf() {
					const uint8 *d = bytes.Data();
					const usize n = (usize)bytes.Size();
					if (n < 32 || d[0] != 'D' || d[1] != 'K' || d[2] != 'I' || d[3] != 'F')
						return false;
					const bool isVp8 = Tag(d + 8, 'V', 'P', '8', '0');
					const bool isVp9 = Tag(d + 8, 'V', 'P', '9', '0');
					const bool isAv1 = Tag(d + 8, 'A', 'V', '0', '1');
					if (!isVp8 && !isVp9 && !isAv1)
						return false; // fourcc inconnu -> échec propre
					const int32 w = (int32)(d[12] | (d[13] << 8));
					const int32 h = (int32)(d[14] | (d[15] << 8));
					const uint32 rate = RdU32LE(d + 16);  // framerate numerator
					const uint32 scale = RdU32LE(d + 20); // framerate denominator
					usize pos = 32;
					while (pos + 12 <= n) {
						const uint32 sz = RdU32LE(d + pos);
						if (pos + 12 + sz > n)
							break;
						NkFrameRef fr;
						fr.offset = pos + 12;
						fr.size = sz;
						frames.PushBack(fr);
						pos += 12 + (usize)sz;
					}
					if (frames.Size() == 0)
						return false;
					info.container = NkString("ivf");
					info.width = w;
					info.height = h;
					info.fps = (scale > 0) ? ((double)rate / (double)scale) : 25.0;
					if (isVp9) {
						if (!Vp9ScanUnits())
							return false;
						codec = NkCodec::NK_Codec_VP9;
						info.codec = NkString("vp9");
						info.frameCount = (int32)vp9DisplayUnits.Size();
					} else if (isAv1) {
						// Une trame IVF = une temporal unit AV1 (le StreamDecoder gère les
						// TU multi-OBU et les trames cachées : le nombre de trames AFFICHÉES
						// peut différer du nombre de TU — mapping construit par Av1ScanTus).
						if (!Av1ScanTus())
							return false;
						codec = NkCodec::NK_Codec_AV1;
						info.codec = NkString("av1");
						info.frameCount = (int32)av1DisplayTu.Size();
					} else {
						if (!Vp8ScanBlocks())
							return false;
						codec = NkCodec::NK_Codec_VP8;
						info.codec = NkString("vp8");
						info.frameCount = (int32)vp8DisplayBlocks.Size();
					}
					return true;
				}

				// --- Parse TS/M2TS (MPEG Transport Stream) : piste vidéo H264 uniquement ---
				// Contrairement à ParseMov/ParseWebm (samples AVCC contigus dans le fichier), les
				// données d'une image H264 sont ÉPARPILLÉES sur plusieurs paquets TS de 188 octets
				// (payload utile ~184 octets/paquet) : il faut les RÉASSEMBLER. `bytes` (le fichier
				// TS brut) est donc REMPLACÉ par le flux Annex-B reconstruit (une entrée `frames[i]`
				// = un paquet PES complet, SPS/PPS PRÉFIXÉS depuis le dernier jeu vu en flux si ce
				// paquet ne les répète pas lui-même — même logique que MOV/WebM qui les stockent hors
				// bande, sauf qu'ici SPS/PPS sont EN BANDE, normal pour du TS/broadcast).
				bool ParseTs() {
					const uint8 *d = bytes.Data();
					const usize n = (usize)bytes.Size();
					const int32 pktSize = DetectTsPacketSize(d, n);
					if (pktSize == 0)
						return false;
					const int32 syncOff = (pktSize == 192) ? 4 : 0;
					const int32 pmtPid = FindPmtPid(d, n, pktSize, syncOff);
					if (pmtPid < 0)
						return false;
					int32 streamType = 0;
					const int32 vpid = FindVideoPid(d, n, pktSize, syncOff, pmtPid, &streamType);
					if (vpid < 0)
						return false; // pas de piste H264/MPEG-2 (HEVC non branché) -> échec propre

					// ── MPEG-2 Video (stream_type 0x02) : réassemble l'ES complet (PES headers
					// retirés, payloads concaténés — pas de découpage par image nécessaire :
					// NkMpeg2Decoder::DecodeAll consomme le flux entier), puis MÊME chemin que
					// le .m2v (FinishMpeg2Es : fps du sequence header + décodage complet).
					if (streamType == 0x02) {
						NkVector<nk_uint8> esBytes;
						NkVector<nk_uint8> curPes;
						bool havePes = false;
						auto flushPesM2 = [&]() {
							// PES vidéo : 00 00 01 <stream_id E0..EF>, en-tête 9 + PES_header_data_length.
							if (curPes.Size() >= 9 && curPes[0] == 0 && curPes[1] == 0 && curPes[2] == 1 &&
								curPes[3] >= 0xE0 && curPes[3] <= 0xEF) {
								const usize esStart = 9 + (usize)curPes[8];
								for (usize k = esStart; k < curPes.Size(); ++k)
									esBytes.PushBack(curPes[k]);
							}
							curPes.Resize(0);
						};
						for (usize p = (usize)syncOff; p + 188 <= n; p += (usize)pktSize) {
							if (d[p] != 0x47)
								continue;
							const int32 pid = (((int32)(d[p + 1] & 0x1F)) << 8) | d[p + 2];
							if (pid != vpid)
								continue;
							const bool pusi = (d[p + 1] & 0x40) != 0;
							const int32 afc = (d[p + 3] >> 4) & 0x3;
							usize payload = p + 4;
							if (afc == 2)
								continue; // adaptation seule, pas de payload
							if (afc == 3) {
								const int32 al = d[payload];
								payload += 1 + (usize)al;
							}
							if (payload > p + 188)
								continue;
							if (pusi) {
								flushPesM2();
								havePes = true;
							}
							if (havePes)
								for (usize i = payload; i < p + 188; ++i)
									curPes.PushBack(d[i]);
						}
						flushPesM2();
						if (esBytes.Size() == 0)
							return false;
						bytes = traits::NkMove(esBytes); // remplace les paquets TS bruts par l'ES
						backend = NkBackend::NK_Backend_TS;
						return FinishMpeg2Es(bytes.Data(), (usize)bytes.Size(), "ts");
					}

					NkVector<nk_uint8> outBytes;
					NkVector<nk_uint8> curPes;
					NkVector<nk_uint8> cachedSps, cachedPps;
					bool havePes = false;

					auto flushPes = [&]() {
						if (curPes.Size() < 9 || !(curPes[0] == 0 && curPes[1] == 0 && curPes[2] == 1)) {
							curPes.Resize(0);
							return;
						}
						const usize hdrDataLen = curPes[8]; // PES_header_data_length
						const usize esStart = 9 + hdrDataLen;
						if (esStart >= curPes.Size()) {
							curPes.Resize(0);
							return;
						}
						const uint8 *es = curPes.Data() + esStart;
						const usize esSize = curPes.Size() - esStart;
						NkVector<NkH264Nal> nals;
						NkH264Decoder::SplitNalsAnnexB(es, esSize, nals);
						bool hasSps = false, hasPps = false, hasSlice = false;
						for (uint64 i = 0; i < nals.Size(); ++i) {
							if (nals[i].type == 7) {
								hasSps = true;
								cachedSps.Resize(0);
								for (usize k = 0; k < nals[i].size; ++k)
									cachedSps.PushBack(es[nals[i].offset + k]);
							} else if (nals[i].type == 8) {
								hasPps = true;
								cachedPps.Resize(0);
								for (usize k = 0; k < nals[i].size; ++k)
									cachedPps.PushBack(es[nals[i].offset + k]);
							} else if (nals[i].type == 1 || nals[i].type == 5) {
								hasSlice = true;
							}
						}
						if (!hasSlice) { // paquet audio/AUD/SEI seul -> rien à décoder ici
							curPes.Resize(0);
							return;
						}
						const usize frameStart = outBytes.Size();
						auto appendStartCode = [&]() {
							outBytes.PushBack(0);
							outBytes.PushBack(0);
							outBytes.PushBack(0);
							outBytes.PushBack(1);
						};
						if (!hasSps && cachedSps.Size() > 0) {
							appendStartCode();
							for (uint64 k = 0; k < cachedSps.Size(); ++k)
								outBytes.PushBack(cachedSps[k]);
						}
						if (!hasPps && cachedPps.Size() > 0) {
							appendStartCode();
							for (uint64 k = 0; k < cachedPps.Size(); ++k)
								outBytes.PushBack(cachedPps[k]);
						}
						for (usize k = esStart; k < curPes.Size(); ++k)
							outBytes.PushBack(curPes[k]);
						NkFrameRef fr;
						fr.offset = frameStart;
						fr.size = outBytes.Size() - frameStart;
						frames.PushBack(fr);
						curPes.Resize(0);
					};

					for (usize p = (usize)syncOff; p + 188 <= n; p += (usize)pktSize) {
						if (d[p] != 0x47)
							continue;
						const int32 pid = (((int32)(d[p + 1] & 0x1F)) << 8) | d[p + 2];
						if (pid != vpid)
							continue;
						const bool pusi = (d[p + 1] & 0x40) != 0;
						const int32 afc = (d[p + 3] >> 4) & 0x3;
						usize payload = p + 4;
						if (afc == 2)
							continue; // adaptation seule, pas de payload
						if (afc == 3) {
							const int32 al = d[payload];
							payload += 1 + (usize)al;
						}
						if (payload > p + 188)
							continue;
						if (pusi) {
							flushPes();
							havePes = true;
						}
						if (havePes)
							for (usize i = payload; i < p + 188; ++i)
								curPes.PushBack(d[i]);
					}
					flushPes();
					if (frames.Size() == 0)
						return false;

					bytes = traits::NkMove(outBytes); // remplace les paquets TS bruts par l'ES assemblé
					backend = NkBackend::NK_Backend_TS; // AVANT ScanH264Keyframes (convention Annex-B)
					codec = NkCodec::NK_Codec_H264;
					info.codec = NkString("h264");
					info.container = NkString("ts");
					// Dimensions via le dernier SPS vu (TS n'a pas d'équivalent PixelWidth/Height).
					NkH264Sps sps;
					if (cachedSps.Size() > 0 &&
						NkH264Decoder::ParseSps(cachedSps.Data(), (usize)cachedSps.Size(), sps) && sps.valid) {
						info.width = sps.width;
						info.height = sps.height;
					}
					info.frameCount = (int32)frames.Size();
					// Pas d'horodatage simplement exploitable (PCR/PTS 90 kHz, wrap 33 bits) sans
					// démuxage complet du PES : repli sur 25 fps, cohérent avec l'estimation MOV/WebM
					// en l'absence de métadonnée exacte.
					info.fps = 25.0;
					ScanH264Keyframes();
					return true;
				}

				// Termine l'ouverture d'un flux élémentaire MPEG-2 (.m2v direct OU ES
				// réassemblé depuis un TS) : fps/dimensions depuis le sequence header
				// (00 00 01 B3), puis décodage COMPLET via NkMpeg2Decoder::DecodeAll (le
				// décodeur gère le DPB + le réordonnancement des B et rend les images en
				// ORDRE D'AFFICHAGE). `containerName` = "m2v" ou "ts".
				bool FinishMpeg2Es(const uint8 *es, usize esSize, const char *containerName) {
					double fps = 0.0;
					int32 seqW = 0, seqH = 0;
					for (usize p = 0; p + 8 <= esSize; ++p) {
						if (es[p] == 0 && es[p + 1] == 0 && es[p + 2] == 1 && es[p + 3] == 0xB3) {
							seqW = ((int32)es[p + 4] << 4) | (es[p + 5] >> 4);
							seqH = (((int32)es[p + 5] & 0x0F) << 8) | es[p + 6];
							fps = Mpeg2FrameRateFromCode(es[p + 7] & 0x0F);
							break;
						}
					}
					char errmsg[256] = {0};
					if (!NkMpeg2Decoder::DecodeAll(es, esSize, mpeg2Frames, errmsg, sizeof(errmsg)) &&
						mpeg2Frames.Size() == 0)
						return false; // échec dur sans aucune image (ex. flux entrelacé refusé)
					if (mpeg2Frames.Size() == 0)
						return false;
					codec = NkCodec::NK_Codec_MPEG2;
					info.codec = NkString("mpeg2");
					info.container = NkString(containerName);
					info.width = mpeg2Frames[0].width > 0 ? mpeg2Frames[0].width : seqW;
					info.height = mpeg2Frames[0].height > 0 ? mpeg2Frames[0].height : seqH;
					info.frameCount = (int32)mpeg2Frames.Size();
					info.fps = fps > 0.0 ? fps : 25.0;
					return true;
				}

				// --- Parse un flux élémentaire MPEG-2 Video brut (.m2v) ---
				bool ParseMpeg2Es() {
					return FinishMpeg2Es(bytes.Data(), (usize)bytes.Size(), "m2v");
				}

				// --- Parse Ogg/Theora (.ogv) ---
				// NkTheoraDecoder consomme le conteneur Ogg ENTIER (Open + boucle
				// DecodeNextFrame) et ignore les autres flux logiques (Vorbis…). Le reader
				// ne re-démuxe donc PAS les pages pour décoder — il fait seulement un
				// parcours Ogg minimal pour connaître `frameCount` à l'avance (nombre de
				// paquets DONNÉES du flux Theora = paquets terminés par le lacing, moins
				// les 3 en-têtes) et lire la cadence FRN/FRD (en-tête d'identification,
				// big-endian, offsets 22/26).
				bool ParseOgv() {
					const uint8 *d = bytes.Data();
					const usize n = (usize)bytes.Size();
					if (!NkTheoraDecoder::Probe(d, n))
						return false; // Ogg sans flux Theora (ex. .ogg audio pur) -> échec propre
					NkString err;
					if (!theoraDec.Open(d, n, &err))
						return false;
					// Passe 1 : serial du flux Theora + fps depuis l'en-tête d'identification
					// (1er paquet de la page BOS : 0x80 "theora" … FRN@22 FRD@26, big-endian).
					uint32 serial = 0;
					bool haveSerial = false;
					double fps = 0.0;
					{
						usize pos = 0;
						NkOggPageView pg;
						while (pos < n && OggReadPage(d, n, pos, pg)) {
							if ((pg.headerType & 0x02) != 0 && pg.next - pg.payloadOffset >= 30) {
								const uint8 *pl = d + pg.payloadOffset;
								if (pl[0] == 0x80 && pl[1] == 't' && pl[2] == 'h' && pl[3] == 'e' && pl[4] == 'o' &&
									pl[5] == 'r' && pl[6] == 'a') {
									serial = pg.serial;
									haveSerial = true;
									const uint32 frn = RdU32BE(pl + 22);
									const uint32 frd = RdU32BE(pl + 26);
									if (frn > 0 && frd > 0)
										fps = (double)frn / (double)frd;
									break;
								}
							}
							pos = pg.next;
						}
					}
					if (!haveSerial)
						return false;
					// Passe 2 : compte les paquets du flux (un paquet se termine à une valeur
					// de lacing < 255 ; un paquet multi-pages n'est compté qu'une fois, à sa
					// terminaison). Paquets données = total - 3 en-têtes (0x80/0x81/0x82).
					int32 packetCount = 0;
					{
						usize pos = 0;
						NkOggPageView pg;
						while (pos < n && OggReadPage(d, n, pos, pg)) {
							if (pg.serial == serial)
								for (int32 i = 0; i < pg.nsegs; ++i)
									if (pg.segTable[i] < 255)
										++packetCount;
							pos = pg.next;
						}
					}
					if (packetCount <= 3)
						return false;
					codec = NkCodec::NK_Codec_Theora;
					info.codec = NkString("theora");
					info.container = NkString("ogv");
					info.width = theoraDec.PictureWidth();
					info.height = theoraDec.PictureHeight();
					info.frameCount = packetCount - 3;
					info.fps = fps > 0.0 ? fps : 25.0;
					theoraNextIndex = 0;
					return true;
				}

				// --- Parse FLV (Flash Video) : piste vidéo H264 uniquement ---
				// Conteneur par TAGS séquentiels (pas de table d'échantillons). ⭐ H264-en-FLV
				// utilise EXACTEMENT le même AVCDecoderConfigurationRecord (`AVCPacketType==0`) et
				// le même format NALU longueur-préfixé (`AVCPacketType==1`) que la boîte `avcC`
				// ISOBMFF -> `ParseAvcCBytes` + le chemin de décodage AVCC existant (comme MOV) sont
				// réutilisés SANS AUCUN CHANGEMENT (contrairement à TS qui est Annex-B en bande).
				bool ParseFlv() {
					const uint8 *d = bytes.Data();
					const usize n = (usize)bytes.Size();
					if (n < 13 || !(d[0] == 'F' && d[1] == 'L' && d[2] == 'V'))
						return false;
					const uint32 headerSize = RdU32BE(d + 5);
					if ((usize)headerSize + 4 > n)
						return false;
					usize pos = (usize)headerSize + 4; // header + 1er PreviousTagSize (toujours 0)
					NkVector<int64> ts;
					while (pos + 11 <= n) {
						const uint8 tagType = d[pos];
						const uint32 dataSize = ((uint32)d[pos + 1] << 16) | ((uint32)d[pos + 2] << 8) | d[pos + 3];
						const uint32 tsLow = ((uint32)d[pos + 4] << 16) | ((uint32)d[pos + 5] << 8) | d[pos + 6];
						const uint32 tsExt = d[pos + 7];
						const int64 timestampMs = (int64)(((uint32)tsExt << 24) | tsLow);
						const usize dataStart = pos + 11;
						if (dataStart + (usize)dataSize > n)
							break;
						if (tagType == 9 && dataSize >= 5) { // TagType 9 = vidéo
							const uint8 codecId = d[dataStart] & 0x0F;
							if (codecId == 7) { // AVC/H264
								const uint8 pktType = d[dataStart + 1];
								if (pktType == 0) { // AVCDecoderConfigurationRecord (SPS/PPS)
									ParseAvcCBytes(d + dataStart + 5, (usize)dataSize - 5);
								} else if (pktType == 1 && dataSize > 5) { // NALU(s), AVCC longueur-préfixé
									NkFrameRef fr;
									fr.offset = dataStart + 5;
									fr.size = (usize)dataSize - 5;
									frames.PushBack(fr);
									ts.PushBack(timestampMs);
								}
							}
						}
						pos = dataStart + (usize)dataSize + 4; // + PreviousTagSize suivant
					}
					if (frames.Size() == 0 || h264Sps.Size() == 0 || h264Pps.Size() == 0)
						return false;
					double fps = 25.0;
					if (ts.Size() >= 2 && ts[ts.Size() - 1] > ts[0])
						fps = 1000.0 * (double)(ts.Size() - 1) / (double)(ts[ts.Size() - 1] - ts[0]);
					codec = NkCodec::NK_Codec_H264;
					info.codec = NkString("h264");
					info.container = NkString("flv");
					info.frameCount = (int32)frames.Size();
					info.fps = fps;
					NkH264Sps sps;
					if (h264Sps.Size() > 0 && NkH264Decoder::ParseSps(h264Sps.Data(), (usize)h264Sps.Size(), sps) &&
						sps.valid) {
						info.width = sps.width;
						info.height = sps.height;
					}
					backend = NkBackend::NK_Backend_FLV; // avant ScanH264Keyframes (par cohérence, AVCC ici)
					ScanH264Keyframes();
					return true;
				}

				// Charge un fichier image (PNG/JPEG/BMP/TGA…) -> RGBA via NKImage.
				static bool LoadImageFile(const char *path, int32 index, NkVideoFrame &out) {
					NkImage img;
					if (!img.Load(path, 4))
						return false;
					const int32 w = img.Width(), h = img.Height(), ch = img.Channels();
					const uint8 *px = img.Pixels();
					if (w <= 0 || h <= 0 || !px)
						return false;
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

				// Extension image reconnue (insensible à la casse).
				static bool HasImageExt(const char *s) {
					usize n = 0;
					while (s[n])
						++n;
					auto ends = [&](const char *e) {
						usize m = 0;
						while (e[m])
							++m;
						if (m > n)
							return false;
						for (usize i = 0; i < m; ++i) {
							char a = s[n - m + i];
							if (a >= 'A' && a <= 'Z')
								a = (char)(a - 'A' + 'a');
							if (a != e[i])
								return false;
						}
						return true;
					};
					return ends(".png") || ends(".jpg") || ends(".jpeg") || ends(".bmp") || ends(".tga") ||
						   ends(".qoi") || ends(".ppm");
				}

				// --- Parse une SÉQUENCE d'images (dossier) : chemins triés + dims de la 1re ---
				bool ParseSequence(const char *dir) {
					NkVector<NkString> files = NkDirectory::GetFiles(dir, "*", NkSearchOption::NK_SearchOption_Top_Directory_Only);
					for (uint64 i = 0; i < files.Size(); ++i)
						if (HasImageExt(files[i].CStr()))
							seqPaths.PushBack(files[i]);
					if (seqPaths.Size() == 0)
						return false;
					// Tri lexicographique (frame_001, frame_002, …).
					for (uint64 i = 0; i + 1 < seqPaths.Size(); ++i) {
						uint64 mn = i;
						for (uint64 j = i + 1; j < seqPaths.Size(); ++j)
							if (seqPaths[j].Compare(seqPaths[mn]) < 0)
								mn = j;
						if (mn != i) {
							NkString t = seqPaths[i];
							seqPaths[i] = seqPaths[mn];
							seqPaths[mn] = t;
						}
					}
					NkVideoFrame f0;
					if (!LoadImageFile(seqPaths[0].CStr(), 0, f0))
						return false;
					info.width = f0.width;
					info.height = f0.height;
					info.frameCount = (int32)seqPaths.Size();
					info.fps = 30.0; // débit par défaut (inconnu pour une séquence)
					info.codec = NkString("image");
					info.container = NkString("sequence");
					return true;
				}
