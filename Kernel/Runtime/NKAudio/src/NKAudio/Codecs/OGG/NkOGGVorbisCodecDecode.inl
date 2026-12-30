/**
 * @file NkOGGVorbisCodecDecode.inl
 * @brief Le décodage des paquets Vorbis : fenêtres, plancher, décodage d'un paquet audio et fin de trame,
 *        première trame, puis la lecture des en-têtes d'identification, de commentaires et de réglages
 *        (NkStartDecoder).
 * @note Morceau de NkOGGVorbisCodec.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms
 *       nkentseu::audio::vorbis, sous la garde NK_VORBIS_HEADER_ONLY ; il se sert des macros et des fonctions
 *       internes (static) du fichier ; il ne se compile pas seul et ne s'inclut nulle part ailleurs.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */


			static float32 *getWindow(NkVorbisDecoder *f, int32 len) {
				len <<= 1;
				if (len == f->blocksize0)
					return f->window[0];
				if (len == f->blocksize1)
					return f->window[1];
				return NULL;
			}

#ifndef NK_VORBIS_NO_DEFER_FLOOR
			typedef int16 YTYPE;
#else
			typedef int32 YTYPE;
#endif
			static int32 NkDoFloor(NkVorbisDecoder *f, NkMapping *map, int32 i, int32 n, float32 *target, YTYPE *finalY,
								   uint8 *step2Flag) {
				int32 n2 = n >> 1;
				int32 s = map->chan[i].mux, floor;
				floor = map->submapFloor[s];
				if (f->floorTypes[floor] == 0) {
					return error(f, NK_VorbisError_Invalid_Stream);
				} else {
					NkFloor1 *g = &f->floorConfig[floor].floor1;
					int32 j, q;
					int32 lx = 0, ly = finalY[0] * g->floor1Multiplier;
					for (q = 1; q < g->values; ++q) {
						j = g->sortedOrder[q];
#ifndef NK_VORBIS_NO_DEFER_FLOOR
						NKENTSEU_UNUSED(step2Flag);
						if (finalY[j] >= 0)
#else
						if (step2Flag[j])
#endif
						{
							int32 hy = finalY[j] * g->floor1Multiplier;
							int32 hx = g->Xlist[j];
							if (lx != hx)
								NkDrawLine(target, lx, ly, hx, hy, n2);
							CHECK(f);
							lx = hx, ly = hy;
						}
					}
					if (lx < n2) {
						// optimization of: NkDrawLine(target, lx,ly, n,ly, n2);
						for (j = lx; j < n2; ++j)
							LINE_OP(target[j], inverseDbTable[ly]);
						CHECK(f);
					}
				}
				return true;
			}

			// The meaning of "left" and "right"
			//
			// For a given frame:
			//     we compute samples from 0..n
			//     windowCenter is n/2
			//     we'll window and mix the samples from leftStart to leftEnd with data from the previous frame
			//     all of the samples from leftEnd to rightStart can be output without mixing; however,
			//        this interval is 0-length except when transitioning between int16 and int64 frames
			//     all of the samples from rightStart to rightEnd need to be mixed with the next frame,
			//        which we don't have, so those get saved in a buffer
			//     frame N's rightEnd-rightStart, the number of samples to mix with the next frame,
			//        has to be the same as frame N+1's leftEnd-leftStart (which they are by
			//        construction)

			static int32 NkVorbisDecodeInitial(NkVorbisDecoder *f, int32 *pLeftStart, int32 *pLeftEnd,
											   int32 *pRightStart, int32 *pRightEnd, int32 *mode) {
				NkMode *m;
				int32 i, n, prev, next, windowCenter;
				f->channelBufferStart = f->channelBufferEnd = 0;

			retry:
				if (f->eof)
					return false;
				if (!NkMaybeStartPacket(f))
					return false;
				// check packet type
				if (getBits(f, 1) != 0) {
					if (IS_PUSH_MODE(f))
						return error(f, NK_VorbisError_Bad_Packet_Type);
					while (EOP != NkGet8Packet(f))
						;
					goto retry;
				}

				if (f->alloc.allocBuffer)
					assert(f->alloc.allocBufferLengthInBytes == f->tempOffset);

				i = getBits(f, NkIlog(f->modeCount - 1));
				if (i == EOP)
					return false;
				if (i >= f->modeCount)
					return false;
				*mode = i;
				m = f->modeConfig + i;
				if (m->blockflag) {
					n = f->blocksize1;
					prev = getBits(f, 1);
					next = getBits(f, 1);
				} else {
					prev = next = 0;
					n = f->blocksize0;
				}

				// WINDOWING

				windowCenter = n >> 1;
				if (m->blockflag && !prev) {
					*pLeftStart = (n - f->blocksize0) >> 2;
					*pLeftEnd = (n + f->blocksize0) >> 2;
				} else {
					*pLeftStart = 0;
					*pLeftEnd = windowCenter;
				}
				if (m->blockflag && !next) {
					*pRightStart = (n * 3 - f->blocksize0) >> 2;
					*pRightEnd = (n * 3 + f->blocksize0) >> 2;
				} else {
					*pRightStart = windowCenter;
					*pRightEnd = n;
				}

				return true;
			}

			static int32 NkVorbisDecodePacketRest(NkVorbisDecoder *f, int32 *len, NkMode *m, int32 leftStart,
												  int32 leftEnd, int32 rightStart, int32 rightEnd, int32 *pLeft) {
				NkMapping *map;
				int32 i, j, k, n, n2;
				int32 zeroChannel[256];
				int32 reallyZeroChannel[256];

				// WINDOWING

				NKENTSEU_UNUSED(leftEnd);
				n = f->blocksize[m->blockflag];
				map = &f->mapping[m->mapping];

				// FLOORS
				n2 = n >> 1;

				CHECK(f);

				for (i = 0; i < f->channels; ++i) {
					int32 s = map->chan[i].mux, floor;
					zeroChannel[i] = false;
					floor = map->submapFloor[s];
					if (f->floorTypes[floor] == 0) {
						return error(f, NK_VorbisError_Invalid_Stream);
					} else {
						NkFloor1 *g = &f->floorConfig[floor].floor1;
						if (getBits(f, 1)) {
							int16 *finalY;
							uint8 step2Flag[256];
							static int32 rangeList[4] = {256, 128, 86, 64};
							int32 range = rangeList[g->floor1Multiplier - 1];
							int32 offset = 2;
							finalY = f->finalY[i];
							finalY[0] = getBits(f, NkIlog(range) - 1);
							finalY[1] = getBits(f, NkIlog(range) - 1);
							for (j = 0; j < g->partitions; ++j) {
								int32 pclass = g->partitionClassList[j];
								int32 cdim = g->classDimensions[pclass];
								int32 cbits = g->classSubclasses[pclass];
								int32 csub = (1 << cbits) - 1;
								int32 cval = 0;
								if (cbits) {
									NkCodebook *c = f->codebooks + g->classMasterbooks[pclass];
									DECODE(cval, f, c);
								}
								for (k = 0; k < cdim; ++k) {
									int32 book = g->subclassBooks[pclass][cval & csub];
									cval = cval >> cbits;
									if (book >= 0) {
										int32 temp;
										NkCodebook *c = f->codebooks + book;
										DECODE(temp, f, c);
										finalY[offset++] = temp;
									} else
										finalY[offset++] = 0;
								}
							}
							if (f->validBits == INVALID_BITS)
								goto error; // behavior according to spec
							step2Flag[0] = step2Flag[1] = 1;
							for (j = 2; j < g->values; ++j) {
								int32 low, high, pred, highroom, lowroom, room, val;
								low = g->NkNeighbors[j][0];
								high = g->NkNeighbors[j][1];
								// NkNeighbors(g->Xlist, j, &low, &high);
								pred = NkPredictPoint(g->Xlist[j], g->Xlist[low], g->Xlist[high], finalY[low],
													  finalY[high]);
								val = finalY[j];
								highroom = range - pred;
								lowroom = pred;
								if (highroom < lowroom)
									room = highroom * 2;
								else
									room = lowroom * 2;
								if (val) {
									step2Flag[low] = step2Flag[high] = 1;
									step2Flag[j] = 1;
									if (val >= room)
										if (highroom > lowroom)
											finalY[j] = val - lowroom + pred;
										else
											finalY[j] = pred - val + highroom - 1;
									else if (val & 1)
										finalY[j] = pred - ((val + 1) >> 1);
									else
										finalY[j] = pred + (val >> 1);
								} else {
									step2Flag[j] = 0;
									finalY[j] = pred;
								}
							}

#ifdef NK_VORBIS_NO_DEFER_FLOOR
							NkDoFloor(f, map, i, n, f->floorBuffers[i], finalY, step2Flag);
#else
							// defer final floor computation until _after_ residue
							for (j = 0; j < g->values; ++j) {
								if (!step2Flag[j])
									finalY[j] = -1;
							}
#endif
						} else {
						error:
							zeroChannel[i] = true;
						}
						// So we just defer everything else to later

						// at this point we've decoded the floor into buffer
					}
				}
				CHECK(f);
				// at this point we've decoded all floors

				if (f->alloc.allocBuffer)
					assert(f->alloc.allocBufferLengthInBytes == f->tempOffset);

				// re-enable coupled channels if necessary
				memcpy(reallyZeroChannel, zeroChannel, sizeof(reallyZeroChannel[0]) * f->channels);
				for (i = 0; i < map->couplingSteps; ++i)
					if (!zeroChannel[map->chan[i].magnitude] || !zeroChannel[map->chan[i].angle]) {
						zeroChannel[map->chan[i].magnitude] = zeroChannel[map->chan[i].angle] = false;
					}

				CHECK(f);
				// RESIDUE DECODE
				for (i = 0; i < map->submaps; ++i) {
					float32 *residueBuffers[NK_VORBIS_MAX_CHANNELS];
					int32 r;
					uint8 doNotDecode[256];
					int32 ch = 0;
					for (j = 0; j < f->channels; ++j) {
						if (map->chan[j].mux == i) {
							if (zeroChannel[j]) {
								doNotDecode[ch] = true;
								residueBuffers[ch] = NULL;
							} else {
								doNotDecode[ch] = false;
								residueBuffers[ch] = f->channelBuffers[j];
							}
							++ch;
						}
					}
					r = map->submapResidue[i];
					NkDecodeResidue(f, residueBuffers, ch, n2, r, doNotDecode);
				}

				if (f->alloc.allocBuffer)
					assert(f->alloc.allocBufferLengthInBytes == f->tempOffset);
				CHECK(f);

				// INVERSE COUPLING
				for (i = map->couplingSteps - 1; i >= 0; --i) {
					int32 n2 = n >> 1;
					float32 *m = f->channelBuffers[map->chan[i].magnitude];
					float32 *a = f->channelBuffers[map->chan[i].angle];
					for (j = 0; j < n2; ++j) {
						float32 a2, m2;
						if (m[j] > 0)
							if (a[j] > 0)
								m2 = m[j], a2 = m[j] - a[j];
							else
								a2 = m[j], m2 = m[j] + a[j];
						else if (a[j] > 0)
							m2 = m[j], a2 = m[j] + a[j];
						else
							a2 = m[j], m2 = m[j] - a[j];
						m[j] = m2;
						a[j] = a2;
					}
				}
				CHECK(f);

				// finish decoding the floors
#ifndef NK_VORBIS_NO_DEFER_FLOOR
				for (i = 0; i < f->channels; ++i) {
					if (reallyZeroChannel[i]) {
						memset(f->channelBuffers[i], 0, sizeof(*f->channelBuffers[i]) * n2);
					} else {
						NkDoFloor(f, map, i, n, f->channelBuffers[i], f->finalY[i], NULL);
					}
				}
#else
				for (i = 0; i < f->channels; ++i) {
					if (reallyZeroChannel[i]) {
						memset(f->channelBuffers[i], 0, sizeof(*f->channelBuffers[i]) * n2);
					} else {
						for (j = 0; j < n2; ++j)
							f->channelBuffers[i][j] *= f->floorBuffers[i][j];
					}
				}
#endif

				// INVERSE MDCT
				CHECK(f);
				for (i = 0; i < f->channels; ++i)
					NkInverseMdct(f->channelBuffers[i], n, f, m->blockflag);
				CHECK(f);

				// this shouldn't be necessary, unless we exited on an error
				// and want to flush to get to the next packet
				NkFlushPacket(f);

				if (f->firstDecode) {
					// assume we start so first non-discarded sample is sample 0
					// this isn't to spec, but spec would require us to read ahead
					// and decode the size of all current frames--could be done,
					// but presumably it's not a commonly used feature
					f->currentLoc = 0u - n2; // start of first frame is positioned for discard (NB this is an
											 // intentional uint32 overflow/wrap-around)
					// we might have to discard samples "from" the next frame too,
					// if we're lapping a large block then a small at the start?
					f->discardSamplesDeferred = n - rightEnd;
					f->currentLocValid = true;
					f->firstDecode = false;
				} else if (f->discardSamplesDeferred) {
					if (f->discardSamplesDeferred >= rightStart - leftStart) {
						f->discardSamplesDeferred -= (rightStart - leftStart);
						leftStart = rightStart;
						*pLeft = leftStart;
					} else {
						leftStart += f->discardSamplesDeferred;
						*pLeft = leftStart;
						f->discardSamplesDeferred = 0;
					}
				} else if (f->previousLength == 0 && f->currentLocValid) {
					// we're recovering from a seek... that means we're going to discard
					// the samples from this packet even though we know our position from
					// the last page header, so we need to update the position based on
					// the discarded samples here
					// but wait, the code below is going to add this in itself even
					// on a discard, so we don't need to do it here...
				}

				// check if we have ogg information about the sample # for this packet
				if (f->lastSegWhich == f->endSegWithKnownLoc) {
					// if we have a valid current loc, and this is final:
					if (f->currentLocValid && (f->pageFlag & PAGEFLAG_last_page)) {
						uint32 currentEnd = f->knownLocForPacket;
						// then let's infer the size of the (probably) int16 final frame
						if (currentEnd < f->currentLoc + (rightEnd - leftStart)) {
							if (currentEnd < f->currentLoc) {
								// negative truncation, that's impossible!
								*len = 0;
							} else {
								*len = currentEnd - f->currentLoc;
							}
							*len += leftStart; // this doesn't seem right, but has no ill effect on my test files
							if (*len > rightEnd)
								*len = rightEnd; // this should never happen
							f->currentLoc += *len;
							return true;
						}
					}
					// otherwise, just set our sample loc
					// guess that the ogg granule pos refers to the _middle_ of the
					// last frame?
					// set f->currentLoc to the position of leftStart
					f->currentLoc = f->knownLocForPacket - (n2 - leftStart);
					f->currentLocValid = true;
				}
				if (f->currentLocValid)
					f->currentLoc += (rightStart - leftStart);

				if (f->alloc.allocBuffer)
					assert(f->alloc.allocBufferLengthInBytes == f->tempOffset);
				*len = rightEnd; // ignore samples after the window goes to 0
				CHECK(f);

				return true;
			}

			static int32 NkVorbisDecodePacket(NkVorbisDecoder *f, int32 *len, int32 *pLeft, int32 *pRight) {
				int32 mode, leftEnd, rightEnd;
				if (!NkVorbisDecodeInitial(f, pLeft, &leftEnd, pRight, &rightEnd, &mode))
					return 0;
				return NkVorbisDecodePacketRest(f, len, f->modeConfig + mode, *pLeft, leftEnd, *pRight, rightEnd,
												pLeft);
			}

			static int32 NkVorbisFinishFrame(NkVorbisDecoder *f, int32 len, int32 left, int32 right) {
				int32 prev, i, j;
				// we use right&left (the start of the right- and left-window sin()-regions)
				// to determine how much to return, rather than inferring from the rules
				// (same result, clearer code); 'left' indicates where our sin() window
				// starts, therefore where the previous window's right edge starts, and
				// therefore where to start mixing from the previous buffer. 'right'
				// indicates where our sin() ending-window starts, therefore that's where
				// we start saving, and where our returned-data ends.

				// mixin from previous window
				if (f->previousLength) {
					int32 i, j, n = f->previousLength;
					float32 *w = getWindow(f, n);
					if (w == NULL)
						return 0;
					for (i = 0; i < f->channels; ++i) {
						for (j = 0; j < n; ++j)
							f->channelBuffers[i][left + j] =
								f->channelBuffers[i][left + j] * w[j] + f->previousWindow[i][j] * w[n - 1 - j];
					}
				}

				prev = f->previousLength;

				// last half of this data becomes previous window
				f->previousLength = len - right;

				// @OPTIMIZE: could avoid this copy by float64-buffering the
				// output (flipping previousWindow with channelBuffers), but
				// then previousWindow would have to be 2x as large, and
				// channelBuffers couldn't be temp mem (although they're NOT
				// currently temp mem, they could be (unless we want to level
				// performance by spreading out the computation))
				for (i = 0; i < f->channels; ++i)
					for (j = 0; right + j < len; ++j)
						f->previousWindow[i][j] = f->channelBuffers[i][right + j];

				if (!prev)
					// there was no previous packet, so this data isn't valid...
					// this isn't entirely true, only the would-have-overlapped data
					// isn't valid, but this seems to be what the spec requires
					return 0;

				// truncate a int16 frame
				if (len < right)
					right = len;

				f->samplesOutput += right - left;

				return right - left;
			}

			static int32 NkVorbisPumpFirstFrame(NkVorbisDecoder *f) {
				int32 len, right, left, res;
				res = NkVorbisDecodePacket(f, &len, &left, &right);
				if (res)
					NkVorbisFinishFrame(f, len, left, right);
				return res;
			}

#ifndef NK_VORBIS_NO_PUSHDATA_API
			static int32 NkIsWholePacketPresent(NkVorbisDecoder *f) {
				// make sure that we have the packet available before continuing...
				// this requires a full ogg parse, but we know we can fetch from f->stream

				// instead of coding this out explicitly, we could save the current read state,
				// read the next packet with get8() until end-of-packet, check f->eof, then
				// reset the state? but that would be slower, esp. since we'd have over 256 bytes
				// of state to restore (primarily the page segment table)

				int32 s = f->nextSeg, first = true;
				uint8 *p = f->stream;

				if (s != -1) { // if we're not starting the packet with a 'continue on next page' flag
					for (; s < f->segmentCount; ++s) {
						p += f->segments[s];
						if (f->segments[s] < 255) // stop at first int16 segment
							break;
					}
					// either this continues, or it ends it...
					if (s == f->segmentCount)
						s = -1; // set 'crosses page' flag
					if (p > f->streamEnd)
						return error(f, NK_VorbisError_Need_More_Data);
					first = false;
				}
				for (; s == -1;) {
					uint8 *q;
					int32 n;

					// check that we have the page header ready
					if (p + 26 >= f->streamEnd)
						return error(f, NK_VorbisError_Need_More_Data);
					// validate the page
					if (memcmp(p, oggPageHeader, 4))
						return error(f, NK_VorbisError_Invalid_Stream);
					if (p[4] != 0)
						return error(f, NK_VorbisError_Invalid_Stream);
					if (first) { // the first segment must NOT have 'continuedPacket', later ones MUST
						if (f->previousLength)
							if ((p[5] & PAGEFLAG_continued_packet))
								return error(f, NK_VorbisError_Invalid_Stream);
						// if no previous length, we're resynching, so we can come in on a continued-packet,
						// which we'll just drop
					} else {
						if (!(p[5] & PAGEFLAG_continued_packet))
							return error(f, NK_VorbisError_Invalid_Stream);
					}
					n = p[26];	// segment counts
					q = p + 27; // q points to segment table
					p = q + n;	// advance past header
					// make sure we've read the segment table
					if (p > f->streamEnd)
						return error(f, NK_VorbisError_Need_More_Data);
					for (s = 0; s < n; ++s) {
						p += q[s];
						if (q[s] < 255)
							break;
					}
					if (s == n)
						s = -1; // set 'crosses page' flag
					if (p > f->streamEnd)
						return error(f, NK_VorbisError_Need_More_Data);
					first = false;
				}
				return true;
			}
#endif // !NK_VORBIS_NO_PUSHDATA_API

			static int32 NkStartDecoder(NkVorbisDecoder *f) {
				uint8 header[6], x, y;
				int32 len, i, j, k, maxSubmaps = 0;
				int32 longestFloorlist = 0;

				// first page, first packet
				f->firstDecode = true;

				if (!NkStartPage(f))
					return false;
				// validate page flag
				if (!(f->pageFlag & PAGEFLAG_first_page))
					return error(f, NK_VorbisError_Invalid_First_Page);
				if (f->pageFlag & PAGEFLAG_last_page)
					return error(f, NK_VorbisError_Invalid_First_Page);
				if (f->pageFlag & PAGEFLAG_continued_packet)
					return error(f, NK_VorbisError_Invalid_First_Page);
				// check for expected packet length
				if (f->segmentCount != 1)
					return error(f, NK_VorbisError_Invalid_First_Page);
				if (f->segments[0] != 30) {
					// check for the Ogg skeleton fishead identifying header to refine our error
					if (f->segments[0] == 64 && NkGetn(f, header, 6) && header[0] == 'f' && header[1] == 'i' &&
						header[2] == 's' && header[3] == 'h' && header[4] == 'e' && header[5] == 'a' &&
						get8(f) == 'd' && get8(f) == '\0')
						return error(f, NK_VorbisError_OGG_Skeleton_Not_Supported);
					else
						return error(f, NK_VorbisError_Invalid_First_Page);
				}

				// read packet
				// check packet header
				if (get8(f) != NK_VORBIS_PACKET_ID)
					return error(f, NK_VorbisError_Invalid_First_Page);
				if (!NkGetn(f, header, 6))
					return error(f, NK_VorbisError_Unexpected_EOF);
				if (!NkVorbisValidate(header))
					return error(f, NK_VorbisError_Invalid_First_Page);
				// vorbisVersion
				if (get32(f) != 0)
					return error(f, NK_VorbisError_Invalid_First_Page);
				f->channels = get8(f);
				if (!f->channels)
					return error(f, NK_VorbisError_Invalid_First_Page);
				if (f->channels > NK_VORBIS_MAX_CHANNELS)
					return error(f, NK_VorbisError_Too_Many_Channels);
				f->sampleRate = get32(f);
				if (!f->sampleRate)
					return error(f, NK_VorbisError_Invalid_First_Page);
				get32(f); // bitrateMaximum
				get32(f); // bitrateNominal
				get32(f); // bitrateMinimum
				x = get8(f);
				{
					int32 log0, log1;
					log0 = x & 15;
					log1 = x >> 4;
					f->blocksize0 = 1 << log0;
					f->blocksize1 = 1 << log1;
					if (log0 < 6 || log0 > 13)
						return error(f, NK_VorbisError_Invalid_Setup);
					if (log1 < 6 || log1 > 13)
						return error(f, NK_VorbisError_Invalid_Setup);
					if (log0 > log1)
						return error(f, NK_VorbisError_Invalid_Setup);
				}

				// framingFlag
				x = get8(f);
				if (!(x & 1))
					return error(f, NK_VorbisError_Invalid_First_Page);

				// second packet!
				if (!NkStartPage(f))
					return false;

				if (!NkStartPacket(f))
					return false;

				if (!NkNextSegment(f))
					return false;

				if (NkGet8Packet(f) != NK_VORBIS_PACKET_COMMENT)
					return error(f, NK_VorbisError_Invalid_Setup);
				for (i = 0; i < 6; ++i)
					header[i] = NkGet8Packet(f);
				if (!NkVorbisValidate(header))
					return error(f, NK_VorbisError_Invalid_Setup);
				// file vendor
				len = NkGet32Packet(f);
				f->vendor = (char *)NkSetupMalloc(f, sizeof(char) * (len + 1));
				if (f->vendor == NULL)
					return error(f, NK_VorbisError_Out_Of_Memory);
				for (i = 0; i < len; ++i) {
					f->vendor[i] = NkGet8Packet(f);
				}
				f->vendor[len] = (char)'\0';
				// user comments
				f->commentListLength = NkGet32Packet(f);
				f->commentList = NULL;
				if (f->commentListLength > 0) {
					f->commentList = (char **)NkSetupMalloc(f, sizeof(char *) * (f->commentListLength));
					if (f->commentList == NULL)
						return error(f, NK_VorbisError_Out_Of_Memory);
				}

				for (i = 0; i < f->commentListLength; ++i) {
					len = NkGet32Packet(f);
					f->commentList[i] = (char *)NkSetupMalloc(f, sizeof(char) * (len + 1));
					if (f->commentList[i] == NULL)
						return error(f, NK_VorbisError_Out_Of_Memory);

					for (j = 0; j < len; ++j) {
						f->commentList[i][j] = NkGet8Packet(f);
					}
					f->commentList[i][len] = (char)'\0';
				}

				// framingFlag
				x = NkGet8Packet(f);
				if (!(x & 1))
					return error(f, NK_VorbisError_Invalid_Setup);

				NkSkip(f, f->bytesInSeg);
				f->bytesInSeg = 0;

				do {
					len = NkNextSegment(f);
					NkSkip(f, len);
					f->bytesInSeg = 0;
				} while (len);

				// third packet!
				if (!NkStartPacket(f))
					return false;

#ifndef NK_VORBIS_NO_PUSHDATA_API
				if (IS_PUSH_MODE(f)) {
					if (!NkIsWholePacketPresent(f)) {
						// convert error in ogg header to write type
						if (f->error == NK_VorbisError_Invalid_Stream)
							f->error = NK_VorbisError_Invalid_Setup;
						return false;
					}
				}
#endif

				NkCrc32Init(); // always init it, to avoid multithread race conditions

				if (NkGet8Packet(f) != NK_VORBIS_PACKET_SETUP)
					return error(f, NK_VorbisError_Invalid_Setup);
				for (i = 0; i < 6; ++i)
					header[i] = NkGet8Packet(f);
				if (!NkVorbisValidate(header))
					return error(f, NK_VorbisError_Invalid_Setup);

				// codebooks

				f->codebookCount = getBits(f, 8) + 1;
				f->codebooks = (NkCodebook *)NkSetupMalloc(f, sizeof(*f->codebooks) * f->codebookCount);
				if (f->codebooks == NULL)
					return error(f, NK_VorbisError_Out_Of_Memory);
				memset(f->codebooks, 0, sizeof(*f->codebooks) * f->codebookCount);
				for (i = 0; i < f->codebookCount; ++i) {
					uint32 *values;
					int32 ordered, sortedCount;
					int32 total = 0;
					uint8 *lengths;
					NkCodebook *c = f->codebooks + i;
					CHECK(f);
					x = getBits(f, 8);
					if (x != 0x42)
						return error(f, NK_VorbisError_Invalid_Setup);
					x = getBits(f, 8);
					if (x != 0x43)
						return error(f, NK_VorbisError_Invalid_Setup);
					x = getBits(f, 8);
					if (x != 0x56)
						return error(f, NK_VorbisError_Invalid_Setup);
					x = getBits(f, 8);
					c->dimensions = (getBits(f, 8) << 8) + x;
					x = getBits(f, 8);
					y = getBits(f, 8);
					c->entries = (getBits(f, 8) << 16) + (y << 8) + x;
					ordered = getBits(f, 1);
					c->sparse = ordered ? 0 : getBits(f, 1);

					if (c->dimensions == 0 && c->entries != 0)
						return error(f, NK_VorbisError_Invalid_Setup);

					if (c->sparse)
						lengths = (uint8 *)NkSetupTempMalloc(f, c->entries);
					else
						lengths = c->codewordLengths = (uint8 *)NkSetupMalloc(f, c->entries);

					if (!lengths)
						return error(f, NK_VorbisError_Out_Of_Memory);

					if (ordered) {
						int32 currentEntry = 0;
						int32 currentLength = getBits(f, 5) + 1;
						while (currentEntry < c->entries) {
							int32 limit = c->entries - currentEntry;
							int32 n = getBits(f, NkIlog(limit));
							if (currentLength >= 32)
								return error(f, NK_VorbisError_Invalid_Setup);
							if (currentEntry + n > (int32)c->entries) {
								return error(f, NK_VorbisError_Invalid_Setup);
							}
							memset(lengths + currentEntry, currentLength, n);
							currentEntry += n;
							++currentLength;
						}
					} else {
						for (j = 0; j < c->entries; ++j) {
							int32 present = c->sparse ? getBits(f, 1) : 1;
							if (present) {
								lengths[j] = getBits(f, 5) + 1;
								++total;
								if (lengths[j] == 32)
									return error(f, NK_VorbisError_Invalid_Setup);
							} else {
								lengths[j] = NO_CODE;
							}
						}
					}

					if (c->sparse && total >= c->entries >> 2) {
						// convert sparse items to non-sparse!
						if (c->entries > (int32)f->setupTempMemoryRequired)
							f->setupTempMemoryRequired = c->entries;

						c->codewordLengths = (uint8 *)NkSetupMalloc(f, c->entries);
						if (c->codewordLengths == NULL)
							return error(f, NK_VorbisError_Out_Of_Memory);
						memcpy(c->codewordLengths, lengths, c->entries);
						NkSetupTempFree(
							f, lengths,
							c->entries); // note this is only safe if there have been no intervening temp mallocs!
						lengths = c->codewordLengths;
						c->sparse = 0;
					}

					// compute the size of the sorted tables
					if (c->sparse) {
						sortedCount = total;
					} else {
						sortedCount = 0;
#ifndef NK_VORBIS_NO_HUFFMAN_BINARY_SEARCH
						for (j = 0; j < c->entries; ++j)
							if (lengths[j] > NK_VORBIS_FAST_HUFFMAN_LENGTH && lengths[j] != NO_CODE)
								++sortedCount;
#endif
					}

					c->sortedEntries = sortedCount;
					values = NULL;

					CHECK(f);
					if (!c->sparse) {
						c->codewords = (uint32 *)NkSetupMalloc(f, sizeof(c->codewords[0]) * c->entries);
						if (!c->codewords)
							return error(f, NK_VorbisError_Out_Of_Memory);
					} else {
						uint32 size;
						if (c->sortedEntries) {
							c->codewordLengths = (uint8 *)NkSetupMalloc(f, c->sortedEntries);
							if (!c->codewordLengths)
								return error(f, NK_VorbisError_Out_Of_Memory);
							c->codewords = (uint32 *)NkSetupTempMalloc(f, sizeof(*c->codewords) * c->sortedEntries);
							if (!c->codewords)
								return error(f, NK_VorbisError_Out_Of_Memory);
							values = (uint32 *)NkSetupTempMalloc(f, sizeof(*values) * c->sortedEntries);
							if (!values)
								return error(f, NK_VorbisError_Out_Of_Memory);
						}
						size = c->entries + (sizeof(*c->codewords) + sizeof(*values)) * c->sortedEntries;
						if (size > f->setupTempMemoryRequired)
							f->setupTempMemoryRequired = size;
					}

					if (!NkComputeCodewords(c, lengths, c->entries, values)) {
						if (c->sparse)
							NkSetupTempFree(f, values, 0);
						return error(f, NK_VorbisError_Invalid_Setup);
					}

					if (c->sortedEntries) {
						// allocate an extra slot for sentinels
						c->sortedCodewords =
							(uint32 *)NkSetupMalloc(f, sizeof(*c->sortedCodewords) * (c->sortedEntries + 1));
						if (c->sortedCodewords == NULL)
							return error(f, NK_VorbisError_Out_Of_Memory);
						// allocate an extra slot at the front so that c->sortedValues[-1] is defined
						// so that we can catch that case without an extra if
						c->sortedValues = (int32 *)NkSetupMalloc(f, sizeof(*c->sortedValues) * (c->sortedEntries + 1));
						if (c->sortedValues == NULL)
							return error(f, NK_VorbisError_Out_Of_Memory);
						++c->sortedValues;
						c->sortedValues[-1] = -1;
						NkComputeSortedHuffman(c, lengths, values);
					}

					if (c->sparse) {
						NkSetupTempFree(f, values, sizeof(*values) * c->sortedEntries);
						NkSetupTempFree(f, c->codewords, sizeof(*c->codewords) * c->sortedEntries);
						NkSetupTempFree(f, lengths, c->entries);
						c->codewords = NULL;
					}

					NkComputeAcceleratedHuffman(c);

					CHECK(f);
					c->lookupType = getBits(f, 4);
					if (c->lookupType > 2)
						return error(f, NK_VorbisError_Invalid_Setup);
					if (c->lookupType > 0) {
						uint16 *mults;
						c->minimumValue = NkFloat32Unpack(getBits(f, 32));
						c->deltaValue = NkFloat32Unpack(getBits(f, 32));
						c->valueBits = getBits(f, 4) + 1;
						c->sequenceP = getBits(f, 1);
						if (c->lookupType == 1) {
							int32 values = NkLookup1Values(c->entries, c->dimensions);
							if (values < 0)
								return error(f, NK_VorbisError_Invalid_Setup);
							c->lookupValues = (uint32)values;
						} else {
							c->lookupValues = c->entries * c->dimensions;
						}
						if (c->lookupValues == 0)
							return error(f, NK_VorbisError_Invalid_Setup);
						mults = (uint16 *)NkSetupTempMalloc(f, sizeof(mults[0]) * c->lookupValues);
						if (mults == NULL)
							return error(f, NK_VorbisError_Out_Of_Memory);
						for (j = 0; j < (int32)c->lookupValues; ++j) {
							int32 q = getBits(f, c->valueBits);
							if (q == EOP) {
								NkSetupTempFree(f, mults, sizeof(mults[0]) * c->lookupValues);
								return error(f, NK_VorbisError_Invalid_Setup);
							}
							mults[j] = q;
						}

#ifndef NK_VORBIS_DIVIDES_IN_CODEBOOK
						if (c->lookupType == 1) {
							int32 len, sparse = c->sparse;
							float32 last = 0;
							// pre-expand the lookup1-style multiplicands, to avoid a divide in the inner loop
							if (sparse) {
								if (c->sortedEntries == 0)
									goto NkSkip;
								c->multiplicands = (codetype *)NkSetupMalloc(f, sizeof(c->multiplicands[0]) *
																					c->sortedEntries * c->dimensions);
							} else
								c->multiplicands = (codetype *)NkSetupMalloc(f, sizeof(c->multiplicands[0]) *
																					c->entries * c->dimensions);
							if (c->multiplicands == NULL) {
								NkSetupTempFree(f, mults, sizeof(mults[0]) * c->lookupValues);
								return error(f, NK_VorbisError_Out_Of_Memory);
							}
							len = sparse ? c->sortedEntries : c->entries;
							for (j = 0; j < len; ++j) {
								uint32 z = sparse ? c->sortedValues[j] : j;
								uint32 div = 1;
								for (k = 0; k < c->dimensions; ++k) {
									int32 off = (z / div) % c->lookupValues;
									float32 val = mults[off] * c->deltaValue + c->minimumValue + last;
									c->multiplicands[j * c->dimensions + k] = val;
									if (c->sequenceP)
										last = val;
									if (k + 1 < c->dimensions) {
										if (div > UINT_MAX / (uint32)c->lookupValues) {
											NkSetupTempFree(f, mults, sizeof(mults[0]) * c->lookupValues);
											return error(f, NK_VorbisError_Invalid_Setup);
										}
										div *= c->lookupValues;
									}
								}
							}
							c->lookupType = 2;
						} else
#endif
						{
							float32 last = 0;
							CHECK(f);
							c->multiplicands =
								(codetype *)NkSetupMalloc(f, sizeof(c->multiplicands[0]) * c->lookupValues);
							if (c->multiplicands == NULL) {
								NkSetupTempFree(f, mults, sizeof(mults[0]) * c->lookupValues);
								return error(f, NK_VorbisError_Out_Of_Memory);
							}
							for (j = 0; j < (int32)c->lookupValues; ++j) {
								float32 val = mults[j] * c->deltaValue + c->minimumValue + last;
								c->multiplicands[j] = val;
								if (c->sequenceP)
									last = val;
							}
						}
#ifndef NK_VORBIS_DIVIDES_IN_CODEBOOK
					NkSkip:;
#endif
						NkSetupTempFree(f, mults, sizeof(mults[0]) * c->lookupValues);

						CHECK(f);
					}
					CHECK(f);
				}

				// time domain transfers (notused)

				x = getBits(f, 6) + 1;
				for (i = 0; i < x; ++i) {
					uint32 z = getBits(f, 16);
					if (z != 0)
						return error(f, NK_VorbisError_Invalid_Setup);
				}

				// Floors
				f->floorCount = getBits(f, 6) + 1;
				f->floorConfig = (NkFloor *)NkSetupMalloc(f, f->floorCount * sizeof(*f->floorConfig));
				if (f->floorConfig == NULL)
					return error(f, NK_VorbisError_Out_Of_Memory);
				for (i = 0; i < f->floorCount; ++i) {
					f->floorTypes[i] = getBits(f, 16);
					if (f->floorTypes[i] > 1)
						return error(f, NK_VorbisError_Invalid_Setup);
					if (f->floorTypes[i] == 0) {
						Floor0 *g = &f->floorConfig[i].floor0;
						g->order = getBits(f, 8);
						g->rate = getBits(f, 16);
						g->barkMapSize = getBits(f, 16);
						g->amplitudeBits = getBits(f, 6);
						g->amplitudeOffset = getBits(f, 8);
						g->numberOfBooks = getBits(f, 4) + 1;
						for (j = 0; j < g->numberOfBooks; ++j)
							g->bookList[j] = getBits(f, 8);
						return error(f, NK_VorbisError_Feature_Not_Supported);
					} else {
						NkVorbisFloorOrdering p[31 * 8 + 2];
						NkFloor1 *g = &f->floorConfig[i].floor1;
						int32 maxClass = -1;
						g->partitions = getBits(f, 5);
						for (j = 0; j < g->partitions; ++j) {
							g->partitionClassList[j] = getBits(f, 4);
							if (g->partitionClassList[j] > maxClass)
								maxClass = g->partitionClassList[j];
						}
						for (j = 0; j <= maxClass; ++j) {
							g->classDimensions[j] = getBits(f, 3) + 1;
							g->classSubclasses[j] = getBits(f, 2);
							if (g->classSubclasses[j]) {
								g->classMasterbooks[j] = getBits(f, 8);
								if (g->classMasterbooks[j] >= f->codebookCount)
									return error(f, NK_VorbisError_Invalid_Setup);
							}
							for (k = 0; k < 1 << g->classSubclasses[j]; ++k) {
								g->subclassBooks[j][k] = (int16)getBits(f, 8) - 1;
								if (g->subclassBooks[j][k] >= f->codebookCount)
									return error(f, NK_VorbisError_Invalid_Setup);
							}
						}
						g->floor1Multiplier = getBits(f, 2) + 1;
						g->rangebits = getBits(f, 4);
						g->Xlist[0] = 0;
						g->Xlist[1] = 1 << g->rangebits;
						g->values = 2;
						for (j = 0; j < g->partitions; ++j) {
							int32 c = g->partitionClassList[j];
							for (k = 0; k < g->classDimensions[c]; ++k) {
								g->Xlist[g->values] = getBits(f, g->rangebits);
								++g->values;
							}
						}
						// precompute the sorting
						for (j = 0; j < g->values; ++j) {
							p[j].x = g->Xlist[j];
							p[j].id = j;
						}
						qsort(p, g->values, sizeof(p[0]), NkPointCompare);
						for (j = 0; j < g->values - 1; ++j)
							if (p[j].x == p[j + 1].x)
								return error(f, NK_VorbisError_Invalid_Setup);
						for (j = 0; j < g->values; ++j)
							g->sortedOrder[j] = (uint8)p[j].id;
						// precompute the NkNeighbors
						for (j = 2; j < g->values; ++j) {
							int32 low = 0, hi = 0;
							NkNeighbors(g->Xlist, j, &low, &hi);
							g->NkNeighbors[j][0] = low;
							g->NkNeighbors[j][1] = hi;
						}

						if (g->values > longestFloorlist)
							longestFloorlist = g->values;
					}
				}

				// NkResidue
				f->residueCount = getBits(f, 6) + 1;
				f->residueConfig = (NkResidue *)NkSetupMalloc(f, f->residueCount * sizeof(f->residueConfig[0]));
				if (f->residueConfig == NULL)
					return error(f, NK_VorbisError_Out_Of_Memory);
				memset(f->residueConfig, 0, f->residueCount * sizeof(f->residueConfig[0]));
				for (i = 0; i < f->residueCount; ++i) {
					uint8 residueCascade[64];
					NkResidue *r = f->residueConfig + i;
					f->residueTypes[i] = getBits(f, 16);
					if (f->residueTypes[i] > 2)
						return error(f, NK_VorbisError_Invalid_Setup);
					r->begin = getBits(f, 24);
					r->end = getBits(f, 24);
					if (r->end < r->begin)
						return error(f, NK_VorbisError_Invalid_Setup);
					r->partSize = getBits(f, 24) + 1;
					r->classifications = getBits(f, 6) + 1;
					r->classbook = getBits(f, 8);
					if (r->classbook >= f->codebookCount)
						return error(f, NK_VorbisError_Invalid_Setup);
					for (j = 0; j < r->classifications; ++j) {
						uint8 highBits = 0;
						uint8 lowBits = getBits(f, 3);
						if (getBits(f, 1))
							highBits = getBits(f, 5);
						residueCascade[j] = highBits * 8 + lowBits;
					}
					r->residueBooks = (int16(*)[8])NkSetupMalloc(f, sizeof(r->residueBooks[0]) * r->classifications);
					if (r->residueBooks == NULL)
						return error(f, NK_VorbisError_Out_Of_Memory);
					for (j = 0; j < r->classifications; ++j) {
						for (k = 0; k < 8; ++k) {
							if (residueCascade[j] & (1 << k)) {
								r->residueBooks[j][k] = getBits(f, 8);
								if (r->residueBooks[j][k] >= f->codebookCount)
									return error(f, NK_VorbisError_Invalid_Setup);
							} else {
								r->residueBooks[j][k] = -1;
							}
						}
					}
					// precompute the classifications[] array to avoid inner-loop mod/divide
					// call it 'classdata' since we already have r->classifications
					r->classdata =
						(uint8 **)NkSetupMalloc(f, sizeof(*r->classdata) * f->codebooks[r->classbook].entries);
					if (!r->classdata)
						return error(f, NK_VorbisError_Out_Of_Memory);
					memset(r->classdata, 0, sizeof(*r->classdata) * f->codebooks[r->classbook].entries);
					for (j = 0; j < f->codebooks[r->classbook].entries; ++j) {
						int32 classwords = f->codebooks[r->classbook].dimensions;
						int32 temp = j;
						r->classdata[j] = (uint8 *)NkSetupMalloc(f, sizeof(r->classdata[j][0]) * classwords);
						if (r->classdata[j] == NULL)
							return error(f, NK_VorbisError_Out_Of_Memory);
						for (k = classwords - 1; k >= 0; --k) {
							r->classdata[j][k] = temp % r->classifications;
							temp /= r->classifications;
						}
					}
				}

				f->mappingCount = getBits(f, 6) + 1;
				f->mapping = (NkMapping *)NkSetupMalloc(f, f->mappingCount * sizeof(*f->mapping));
				if (f->mapping == NULL)
					return error(f, NK_VorbisError_Out_Of_Memory);
				memset(f->mapping, 0, f->mappingCount * sizeof(*f->mapping));
				for (i = 0; i < f->mappingCount; ++i) {
					NkMapping *m = f->mapping + i;
					int32 mappingType = getBits(f, 16);
					if (mappingType != 0)
						return error(f, NK_VorbisError_Invalid_Setup);
					m->chan = (NkMappingChannel *)NkSetupMalloc(f, f->channels * sizeof(*m->chan));
					if (m->chan == NULL)
						return error(f, NK_VorbisError_Out_Of_Memory);
					if (getBits(f, 1))
						m->submaps = getBits(f, 4) + 1;
					else
						m->submaps = 1;
					if (m->submaps > maxSubmaps)
						maxSubmaps = m->submaps;
					if (getBits(f, 1)) {
						m->couplingSteps = getBits(f, 8) + 1;
						if (m->couplingSteps > f->channels)
							return error(f, NK_VorbisError_Invalid_Setup);
						for (k = 0; k < m->couplingSteps; ++k) {
							m->chan[k].magnitude = getBits(f, NkIlog(f->channels - 1));
							m->chan[k].angle = getBits(f, NkIlog(f->channels - 1));
							if (m->chan[k].magnitude >= f->channels)
								return error(f, NK_VorbisError_Invalid_Setup);
							if (m->chan[k].angle >= f->channels)
								return error(f, NK_VorbisError_Invalid_Setup);
							if (m->chan[k].magnitude == m->chan[k].angle)
								return error(f, NK_VorbisError_Invalid_Setup);
						}
					} else
						m->couplingSteps = 0;

					// reserved field
					if (getBits(f, 2))
						return error(f, NK_VorbisError_Invalid_Setup);
					if (m->submaps > 1) {
						for (j = 0; j < f->channels; ++j) {
							m->chan[j].mux = getBits(f, 4);
							if (m->chan[j].mux >= m->submaps)
								return error(f, NK_VorbisError_Invalid_Setup);
						}
					} else
						// @SPECIFICATION: this case is missing from the spec
						for (j = 0; j < f->channels; ++j)
							m->chan[j].mux = 0;

					for (j = 0; j < m->submaps; ++j) {
						getBits(f, 8); // discard
						m->submapFloor[j] = getBits(f, 8);
						m->submapResidue[j] = getBits(f, 8);
						if (m->submapFloor[j] >= f->floorCount)
							return error(f, NK_VorbisError_Invalid_Setup);
						if (m->submapResidue[j] >= f->residueCount)
							return error(f, NK_VorbisError_Invalid_Setup);
					}
				}

				// Modes
				f->modeCount = getBits(f, 6) + 1;
				for (i = 0; i < f->modeCount; ++i) {
					NkMode *m = f->modeConfig + i;
					m->blockflag = getBits(f, 1);
					m->windowtype = getBits(f, 16);
					m->transformtype = getBits(f, 16);
					m->mapping = getBits(f, 8);
					if (m->windowtype != 0)
						return error(f, NK_VorbisError_Invalid_Setup);
					if (m->transformtype != 0)
						return error(f, NK_VorbisError_Invalid_Setup);
					if (m->mapping >= f->mappingCount)
						return error(f, NK_VorbisError_Invalid_Setup);
				}

				NkFlushPacket(f);

				f->previousLength = 0;

				for (i = 0; i < f->channels; ++i) {
					f->channelBuffers[i] = (float32 *)NkSetupMalloc(f, sizeof(float32) * f->blocksize1);
					f->previousWindow[i] = (float32 *)NkSetupMalloc(f, sizeof(float32) * f->blocksize1 / 2);
					f->finalY[i] = (int16 *)NkSetupMalloc(f, sizeof(int16) * longestFloorlist);
					if (f->channelBuffers[i] == NULL || f->previousWindow[i] == NULL || f->finalY[i] == NULL)
						return error(f, NK_VorbisError_Out_Of_Memory);
					memset(f->channelBuffers[i], 0, sizeof(float32) * f->blocksize1);
#ifdef NK_VORBIS_NO_DEFER_FLOOR
					f->floorBuffers[i] = (float32 *)NkSetupMalloc(f, sizeof(float32) * f->blocksize1 / 2);
					if (f->floorBuffers[i] == NULL)
						return error(f, NK_VorbisError_Out_Of_Memory);
#endif
				}

				if (!NkInitBlocksize(f, 0, f->blocksize0))
					return false;
				if (!NkInitBlocksize(f, 1, f->blocksize1))
					return false;
				f->blocksize[0] = f->blocksize0;
				f->blocksize[1] = f->blocksize1;

#ifdef NK_VORBIS_DIVIDE_TABLE
				if (integerDivideTable[1][1] == 0)
					for (i = 0; i < DIVTAB_NUMER; ++i)
						for (j = 1; j < DIVTAB_DENOM; ++j)
							integerDivideTable[i][j] = i / j;
#endif

				// compute how much temporary memory is needed

				// 1.
				{
					uint32 imdctMem = (f->blocksize1 * sizeof(float32) >> 1);
					uint32 classifyMem;
					int32 i, maxPartRead = 0;
					for (i = 0; i < f->residueCount; ++i) {
						NkResidue *r = f->residueConfig + i;
						uint32 actualSize = f->blocksize1 / 2;
						uint32 limitRBegin = r->begin < actualSize ? r->begin : actualSize;
						uint32 limitREnd = r->end < actualSize ? r->end : actualSize;
						int32 nRead = limitREnd - limitRBegin;
						int32 partRead = nRead / r->partSize;
						if (partRead > maxPartRead)
							maxPartRead = partRead;
					}
#ifndef NK_VORBIS_DIVIDES_IN_RESIDUE
					classifyMem = f->channels * (sizeof(void *) + maxPartRead * sizeof(uint8 *));
#else
					classifyMem = f->channels * (sizeof(void *) + maxPartRead * sizeof(int32 * b));
#endif

					// maximum reasonable partition size is f->blocksize1

					f->tempMemoryRequired = classifyMem;
					if (imdctMem > f->tempMemoryRequired)
						f->tempMemoryRequired = imdctMem;
				}

				if (f->alloc.allocBuffer) {
					assert(f->tempOffset == f->alloc.allocBufferLengthInBytes);
					// check if there's enough temp memory so we don't error later
					if (f->setupOffset + sizeof(*f) + f->tempMemoryRequired > (uint32)f->tempOffset)
						return error(f, NK_VorbisError_Out_Of_Memory);
				}

				// @TODO: NkVorbisSeekStart expects firstAudioPageOffset to point to a page
				// without PAGEFLAG_continued_packet, so this either points to the first page, or
				// the page after the end of the headers. It might be cleaner to point to a page
				// in the middle of the headers, when that's the page where the first audio packet
				// starts, but we'd have to also correctly NkSkip the end of any continued packet in
				// NkVorbisSeekStart.
				if (f->nextSeg == -1) {
					f->firstAudioPageOffset = NkVorbisGetFileOffset(f);
				} else {
					f->firstAudioPageOffset = 0;
				}

				return true;
			}
