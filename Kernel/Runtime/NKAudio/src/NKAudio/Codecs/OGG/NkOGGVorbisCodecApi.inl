/**
 * @file NkOGGVorbisCodecApi.inl
 * @brief L'interface du décodeur Vorbis : création et fermeture, informations et commentaires, flux poussé
 *        (pushdata), recherche dans le flux (seek), ouverture d'un fichier ou d'une mémoire, lecture des trames et
 *        conversion des échantillons (entiers 16 bits, entrelacés ou non, flottants).
 * @note Morceau de NkOGGVorbisCodec.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms
 *       nkentseu::audio::vorbis, sous la garde NK_VORBIS_HEADER_ONLY ; il se sert des macros et des fonctions
 *       internes (static) du fichier ; il ne se compile pas seul et ne s'inclut nulle part ailleurs.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */


			static void NkVorbisDeinit(NkVorbisDecoder *p) {
				int32 i, j;

				NkSetupFree(p, p->vendor);
				for (i = 0; i < p->commentListLength; ++i) {
					NkSetupFree(p, p->commentList[i]);
				}
				NkSetupFree(p, p->commentList);

				if (p->residueConfig) {
					for (i = 0; i < p->residueCount; ++i) {
						NkResidue *r = p->residueConfig + i;
						if (r->classdata) {
							for (j = 0; j < p->codebooks[r->classbook].entries; ++j)
								NkSetupFree(p, r->classdata[j]);
							NkSetupFree(p, r->classdata);
						}
						NkSetupFree(p, r->residueBooks);
					}
				}

				if (p->codebooks) {
					CHECK(p);
					for (i = 0; i < p->codebookCount; ++i) {
						NkCodebook *c = p->codebooks + i;
						NkSetupFree(p, c->codewordLengths);
						NkSetupFree(p, c->multiplicands);
						NkSetupFree(p, c->codewords);
						NkSetupFree(p, c->sortedCodewords);
						// c->sortedValues[-1] is the first entry in the array
						NkSetupFree(p, c->sortedValues ? c->sortedValues - 1 : NULL);
					}
					NkSetupFree(p, p->codebooks);
				}
				NkSetupFree(p, p->floorConfig);
				NkSetupFree(p, p->residueConfig);
				if (p->mapping) {
					for (i = 0; i < p->mappingCount; ++i)
						NkSetupFree(p, p->mapping[i].chan);
					NkSetupFree(p, p->mapping);
				}
				CHECK(p);
				for (i = 0; i < p->channels && i < NK_VORBIS_MAX_CHANNELS; ++i) {
					NkSetupFree(p, p->channelBuffers[i]);
					NkSetupFree(p, p->previousWindow[i]);
#ifdef NK_VORBIS_NO_DEFER_FLOOR
					NkSetupFree(p, p->floorBuffers[i]);
#endif
					NkSetupFree(p, p->finalY[i]);
				}
				for (i = 0; i < 2; ++i) {
					NkSetupFree(p, p->A[i]);
					NkSetupFree(p, p->B[i]);
					NkSetupFree(p, p->C[i]);
					NkSetupFree(p, p->window[i]);
					NkSetupFree(p, p->NkBitReverse[i]);
				}
#ifndef NK_VORBIS_NO_STDIO
				if (p->closeOnFree)
					fclose(p->f);
#endif
			}

			void NkVorbisClose(NkVorbisDecoder *p) {
				if (p == NULL)
					return;
				NkVorbisDeinit(p);
				NkSetupFree(p, p);
			}

			static void NkVorbisInit(NkVorbisDecoder *p, const NkVorbisAllocator *z) {
				memset(p, 0, sizeof(*p)); // NULL out all malloc'd pointers to start
				if (z) {
					p->alloc = *z;
					p->alloc.allocBufferLengthInBytes &= ~7;
					p->tempOffset = p->alloc.allocBufferLengthInBytes;
				}
				p->eof = 0;
				p->error = NK_VorbisError_No_Error;
				p->stream = NULL;
				p->codebooks = NULL;
				p->pageCrcTests = -1;
#ifndef NK_VORBIS_NO_STDIO
				p->closeOnFree = false;
				p->f = NULL;
#endif
			}

			int32 NkVorbisGetSampleOffset(NkVorbisDecoder *f) {
				if (f->currentLocValid)
					return f->currentLoc;
				else
					return -1;
			}

			NkVorbisInfo NkVorbisGetInfo(NkVorbisDecoder *f) {
				NkVorbisInfo d;
				d.channels = f->channels;
				d.sampleRate = f->sampleRate;
				d.setupMemoryRequired = f->setupMemoryRequired;
				d.setupTempMemoryRequired = f->setupTempMemoryRequired;
				d.tempMemoryRequired = f->tempMemoryRequired;
				d.maxFrameSize = f->blocksize1 >> 1;
				return d;
			}

			NkVorbisComment NkVorbisGetComment(NkVorbisDecoder *f) {
				NkVorbisComment d;
				d.vendor = f->vendor;
				d.commentListLength = f->commentListLength;
				d.commentList = f->commentList;
				return d;
			}

			int32 NkVorbisGetError(NkVorbisDecoder *f) {
				int32 e = f->error;
				f->error = NK_VorbisError_No_Error;
				return e;
			}

			static NkVorbisDecoder *NkVorbisAlloc(NkVorbisDecoder *f) {
				NkVorbisDecoder *p = (NkVorbisDecoder *)NkSetupMalloc(f, sizeof(*p));
				return p;
			}

#ifndef NK_VORBIS_NO_PUSHDATA_API

			void NkVorbisFlushPushdata(NkVorbisDecoder *f) {
				f->previousLength = 0;
				f->pageCrcTests = 0;
				f->discardSamplesDeferred = 0;
				f->currentLocValid = false;
				f->firstDecode = false;
				f->samplesOutput = 0;
				f->channelBufferStart = 0;
				f->channelBufferEnd = 0;
			}

			static int32 NkVorbisSearchForPagePushdata(NkVorbisDecoder *f, uint8 *data, int32 dataLen) {
				int32 i, n;
				for (i = 0; i < f->pageCrcTests; ++i)
					f->scan[i].bytesDone = 0;

				// if we have room for more scans, search for them first, because
				// they may cause us to stop early if their header is incomplete
				if (f->pageCrcTests < NK_VORBIS_PUSHDATA_CRC_COUNT) {
					if (dataLen < 4)
						return 0;
					dataLen -= 3; // need to look for 4-byte sequence, so don't miss
								  // one that straddles a boundary
					for (i = 0; i < dataLen; ++i) {
						if (data[i] == 0x4f) {
							if (0 == memcmp(data + i, oggPageHeader, 4)) {
								int32 j, len;
								uint32 crc;
								// make sure we have the whole page header
								if (i + 26 >= dataLen || i + 27 + data[i + 26] >= dataLen) {
									// only read up to this page start, so hopefully we'll
									// have the whole page header start next time
									dataLen = i;
									break;
								}
								// ok, we have it all; compute the length of the page
								len = 27 + data[i + 26];
								for (j = 0; j < data[i + 26]; ++j)
									len += data[i + 27 + j];
								// scan everything up to the embedded crc (which we must 0)
								crc = 0;
								for (j = 0; j < 22; ++j)
									crc = crc32Update(crc, data[i + j]);
								// now process 4 0-bytes
								for (; j < 26; ++j)
									crc = crc32Update(crc, 0);
								// len is the total number of bytes we need to scan
								n = f->pageCrcTests++;
								f->scan[n].bytesLeft = len - j;
								f->scan[n].crcSoFar = crc;
								f->scan[n].goalCrc =
									data[i + 22] + (data[i + 23] << 8) + (data[i + 24] << 16) + (data[i + 25] << 24);
								// if the last frame on a page is continued to the next, then
								// we can't recover the sampleLoc immediately
								if (data[i + 27 + data[i + 26] - 1] == 255)
									f->scan[n].sampleLoc = ~0;
								else
									f->scan[n].sampleLoc =
										data[i + 6] + (data[i + 7] << 8) + (data[i + 8] << 16) + (data[i + 9] << 24);
								f->scan[n].bytesDone = i + j;
								if (f->pageCrcTests == NK_VORBIS_PUSHDATA_CRC_COUNT)
									break;
								// keep going if we still have room for more
							}
						}
					}
				}

				for (i = 0; i < f->pageCrcTests;) {
					uint32 crc;
					int32 j;
					int32 n = f->scan[i].bytesDone;
					int32 m = f->scan[i].bytesLeft;
					if (m > dataLen - n)
						m = dataLen - n;
					// m is the bytes to scan in the current chunk
					crc = f->scan[i].crcSoFar;
					for (j = 0; j < m; ++j)
						crc = crc32Update(crc, data[n + j]);
					f->scan[i].bytesLeft -= m;
					f->scan[i].crcSoFar = crc;
					if (f->scan[i].bytesLeft == 0) {
						// does it match?
						if (f->scan[i].crcSoFar == f->scan[i].goalCrc) {
							// Houston, we have page
							dataLen = n + m;					  // consumption amount is wherever that scan ended
							f->pageCrcTests = -1;				  // drop out of page scan mode
							f->previousLength = 0;				  // decode-but-don't-output one frame
							f->nextSeg = -1;					  // start a new page
							f->currentLoc = f->scan[i].sampleLoc; // set the current sample location
							// to the amount we'd have decoded had we decoded this page
							f->currentLocValid = f->currentLoc != ~0U;
							return dataLen;
						}
						// delete entry
						f->scan[i] = f->scan[--f->pageCrcTests];
					} else {
						++i;
					}
				}

				return dataLen;
			}

			// return value: number of bytes we used
			int32 NkVorbisDecodeFramePushdata(NkVorbisDecoder *f,				// the file we're decoding
											  const uint8 *data, int32 dataLen, // the memory available for decoding
											  int32 *channels,	 // place to write number of float32 * buffers
											  float32 ***output, // place to write float32 ** array of float32 * buffers
											  int32 *samples	 // place to write number of output samples
			) {
				int32 i;
				int32 len, right, left;

				if (!IS_PUSH_MODE(f))
					return error(f, NK_VorbisError_Invalid_API_Mixing);

				if (f->pageCrcTests >= 0) {
					*samples = 0;
					return NkVorbisSearchForPagePushdata(f, (uint8 *)data, dataLen);
				}

				f->stream = (uint8 *)data;
				f->streamEnd = (uint8 *)data + dataLen;
				f->error = NK_VorbisError_No_Error;

				// check that we have the entire packet in memory
				if (!NkIsWholePacketPresent(f)) {
					*samples = 0;
					return 0;
				}

				if (!NkVorbisDecodePacket(f, &len, &left, &right)) {
					// save the actual error we encountered
					enum NkVorbisError error = f->error;
					if (error == NK_VorbisError_Bad_Packet_Type) {
						// flush and resynch
						f->error = NK_VorbisError_No_Error;
						while (NkGet8Packet(f) != EOP)
							if (f->eof)
								break;
						*samples = 0;
						return (int32)(f->stream - data);
					}
					if (error == NK_VorbisError_Continued_Packet_Flag_Invalid) {
						if (f->previousLength == 0) {
							// we may be resynching, in which case it's ok to hit one
							// of these; just discard the packet
							f->error = NK_VorbisError_No_Error;
							while (NkGet8Packet(f) != EOP)
								if (f->eof)
									break;
							*samples = 0;
							return (int32)(f->stream - data);
						}
					}
					// if we get an error while parsing, what to do?
					// well, it DEFINITELY won't work to continue from where we are!
					NkVorbisFlushPushdata(f);
					// restore the error that actually made us bail
					f->error = error;
					*samples = 0;
					return 1;
				}

				// success!
				len = NkVorbisFinishFrame(f, len, left, right);
				for (i = 0; i < f->channels; ++i)
					f->outputs[i] = f->channelBuffers[i] + left;

				if (channels)
					*channels = f->channels;
				*samples = len;
				*output = f->outputs;
				return (int32)(f->stream - data);
			}

			NkVorbisDecoder *NkVorbisOpenPushdata(const uint8 *data, int32 dataLen, // the memory available for decoding
												  int32 *dataUsed, // only defined if result is not NULL
												  int32 *error, const NkVorbisAllocator *alloc) {
				NkVorbisDecoder *f, p;
				NkVorbisInit(&p, alloc);
				p.stream = (uint8 *)data;
				p.streamEnd = (uint8 *)data + dataLen;
				p.pushMode = true;
				if (!NkStartDecoder(&p)) {
					if (p.eof)
						*error = NK_VorbisError_Need_More_Data;
					else
						*error = p.error;
					NkVorbisDeinit(&p);
					return NULL;
				}
				f = NkVorbisAlloc(&p);
				if (f) {
					*f = p;
					*dataUsed = (int32)(f->stream - data);
					*error = 0;
					return f;
				} else {
					NkVorbisDeinit(&p);
					return NULL;
				}
			}
#endif // NK_VORBIS_NO_PUSHDATA_API

			uint32 NkVorbisGetFileOffset(NkVorbisDecoder *f) {
#ifndef NK_VORBIS_NO_PUSHDATA_API
				if (f->pushMode)
					return 0;
#endif
				if (USE_MEMORY(f))
					return (uint32)(f->stream - f->streamStart);
#ifndef NK_VORBIS_NO_STDIO
				return (uint32)(ftell(f->f) - f->fStart);
#endif
			}

#ifndef NK_VORBIS_NO_PULLDATA_API
			//
			// DATA-PULLING API
			//

			static uint32 vorbisFindPage(NkVorbisDecoder *f, uint32 *end, uint32 *last) {
				for (;;) {
					int32 n;
					if (f->eof)
						return 0;
					n = get8(f);
					if (n == 0x4f) { // page header candidate
						uint32 retryLoc = NkVorbisGetFileOffset(f);
						int32 i;
						// check if we're off the end of a fileSection stream
						if (retryLoc - 25 > f->streamLen)
							return 0;
						// check the rest of the header
						for (i = 1; i < 4; ++i)
							if (get8(f) != oggPageHeader[i])
								break;
						if (f->eof)
							return 0;
						if (i == 4) {
							uint8 header[27];
							uint32 i, crc, goal, len;
							for (i = 0; i < 4; ++i)
								header[i] = oggPageHeader[i];
							for (; i < 27; ++i)
								header[i] = get8(f);
							if (f->eof)
								return 0;
							if (header[4] != 0)
								goto invalid;
							goal = header[22] + (header[23] << 8) + (header[24] << 16) + ((uint32)header[25] << 24);
							for (i = 22; i < 26; ++i)
								header[i] = 0;
							crc = 0;
							for (i = 0; i < 27; ++i)
								crc = crc32Update(crc, header[i]);
							len = 0;
							for (i = 0; i < header[26]; ++i) {
								int32 s = get8(f);
								crc = crc32Update(crc, s);
								len += s;
							}
							if (len && f->eof)
								return 0;
							for (i = 0; i < len; ++i)
								crc = crc32Update(crc, get8(f));
							// finished parsing probable page
							if (crc == goal) {
								// we could now check that it's either got the last
								// page flag set, OR it's followed by the capture
								// pattern, but I guess TECHNICALLY you could have
								// a file with garbage between each ogg page and recover
								// from it automatically? So even though that paranoia
								// might decrease the chance of an invalid decode by
								// another 2^32, not worth it since it would hose those
								// invalid-but-useful files?
								if (end)
									*end = NkVorbisGetFileOffset(f);
								if (last) {
									if (header[5] & 0x04)
										*last = 1;
									else
										*last = 0;
								}
								NkSetFileOffset(f, retryLoc - 1);
								return 1;
							}
						}
					invalid:
						// not a valid page, so rewind and look for next one
						NkSetFileOffset(f, retryLoc);
					}
				}
			}

#define SAMPLE_unknown 0xffffffff

			// seeking is implemented with a binary search, which narrows down the range to
			// 64K, before using a linear search (because finding the synchronization
			// pattern can be expensive, and the chance we'd find the end page again is
			// relatively high for small ranges)
			//
			// two initial interpolation-style probes are used at the start of the search
			// to try to bound either side of the binary search sensibly, while still
			// working in O(log n) time if they fail.

			static int32 NkGetSeekPageInfo(NkVorbisDecoder *f, NkProbedPage *z) {
				uint8 header[27], lacing[255];
				int32 i, len;

				// record where the page starts
				z->pageStart = NkVorbisGetFileOffset(f);

				// parse the header
				NkGetn(f, header, 27);
				if (header[0] != 'O' || header[1] != 'g' || header[2] != 'g' || header[3] != 'S')
					return 0;
				NkGetn(f, lacing, header[26]);

				// determine the length of the payload
				len = 0;
				for (i = 0; i < header[26]; ++i)
					len += lacing[i];

				// this implies where the page ends
				z->pageEnd = z->pageStart + 27 + header[26] + len;

				// read the last-decoded sample out of the data
				z->lastDecodedSample = header[6] + (header[7] << 8) + (header[8] << 16) + (header[9] << 24);

				// restore file state to where we were
				NkSetFileOffset(f, z->pageStart);
				return 1;
			}

			// rarely used function to seek back to the preceding page while finding the
			// start of a packet
			static int32 NkGoToPageBefore(NkVorbisDecoder *f, uint32 limitOffset) {
				uint32 previousSafe, end;

				// now we want to seek back 64K from the limit
				if (limitOffset >= 65536 && limitOffset - 65536 >= f->firstAudioPageOffset)
					previousSafe = limitOffset - 65536;
				else
					previousSafe = f->firstAudioPageOffset;

				NkSetFileOffset(f, previousSafe);

				while (vorbisFindPage(f, &end, NULL)) {
					if (end >= limitOffset && NkVorbisGetFileOffset(f) < limitOffset)
						return 1;
					NkSetFileOffset(f, end);
				}

				return 0;
			}

			// implements the search logic for finding a page and starting decoding. if
			// the function succeeds, currentLocValid will be true and currentLoc will
			// be less than or equal to the provided sample number (the closer the
			// better).
			static int32 NkSeekToSampleCoarse(NkVorbisDecoder *f, uint32 sampleNumber) {
				NkProbedPage left, right, mid;
				int32 i, startSegWithKnownLoc, endPos, pageStart;
				uint32 delta, streamLength, padding, lastSampleLimit;
				float64 offset = 0.0, bytesPerSample = 0.0;
				int32 probe = 0;

				// find the last page and validate the target sample
				streamLength = NkVorbisStreamLengthInSamples(f);
				if (streamLength == 0)
					return error(f, NK_VorbisError_Seek_Without_Length);
				if (sampleNumber > streamLength)
					return error(f, NK_VorbisError_Seek_Invalid);

				// this is the maximum difference between the window-center (which is the
				// actual granule position value), and the right-start (which the spec
				// indicates should be the granule position (give or take one)).
				padding = ((f->blocksize1 - f->blocksize0) >> 2);
				if (sampleNumber < padding)
					lastSampleLimit = 0;
				else
					lastSampleLimit = sampleNumber - padding;

				left = f->pFirst;
				while (left.lastDecodedSample == ~0U) {
					// (untested) the first page does not have a 'lastDecodedSample'
					NkSetFileOffset(f, left.pageEnd);
					if (!NkGetSeekPageInfo(f, &left))
						goto error;
				}

				right = f->pLast;
				assert(right.lastDecodedSample != ~0U);

				// starting from the start is handled differently
				if (lastSampleLimit <= left.lastDecodedSample) {
					if (NkVorbisSeekStart(f)) {
						if (f->currentLoc > sampleNumber)
							return error(f, NK_VorbisError_Seek_Failed);
						return 1;
					}
					return 0;
				}

				while (left.pageEnd != right.pageStart) {
					assert(left.pageEnd < right.pageStart);
					// search range in bytes
					delta = right.pageStart - left.pageEnd;
					if (delta <= 65536) {
						// there's only 64K left to search - handle it linearly
						NkSetFileOffset(f, left.pageEnd);
					} else {
						if (probe < 2) {
							if (probe == 0) {
								// first probe (interpolate)
								float64 dataBytes = right.pageEnd - left.pageStart;
								bytesPerSample = dataBytes / right.lastDecodedSample;
								offset = left.pageStart + bytesPerSample * (lastSampleLimit - left.lastDecodedSample);
							} else {
								// second probe (try to bound the other side)
								float64 error = ((float64)lastSampleLimit - mid.lastDecodedSample) * bytesPerSample;
								if (error >= 0 && error < 8000)
									error = 8000;
								if (error < 0 && error > -8000)
									error = -8000;
								offset += error * 2;
							}

							// ensure the offset is valid
							if (offset < left.pageEnd)
								offset = left.pageEnd;
							if (offset > right.pageStart - 65536)
								offset = right.pageStart - 65536;

							NkSetFileOffset(f, (uint32)offset);
						} else {
							// binary search for large ranges (offset by 32K to ensure
							// we don't hit the right page)
							NkSetFileOffset(f, left.pageEnd + (delta / 2) - 32768);
						}

						if (!vorbisFindPage(f, NULL, NULL))
							goto error;
					}

					for (;;) {
						if (!NkGetSeekPageInfo(f, &mid))
							goto error;
						if (mid.lastDecodedSample != ~0U)
							break;
						// (untested) no frames end on this page
						NkSetFileOffset(f, mid.pageEnd);
						assert(mid.pageStart < right.pageStart);
					}

					// if we've just found the last page again then we're in a tricky file,
					// and we're close enough (if it wasn't an interpolation probe).
					if (mid.pageStart == right.pageStart) {
						if (probe >= 2 || delta <= 65536)
							break;
					} else {
						if (lastSampleLimit < mid.lastDecodedSample)
							right = mid;
						else
							left = mid;
					}

					++probe;
				}

				// seek back to start of the last packet
				pageStart = left.pageStart;
				NkSetFileOffset(f, pageStart);
				if (!NkStartPage(f))
					return error(f, NK_VorbisError_Seek_Failed);
				endPos = f->endSegWithKnownLoc;
				assert(endPos >= 0);

				for (;;) {
					for (i = endPos; i > 0; --i)
						if (f->segments[i - 1] != 255)
							break;

					startSegWithKnownLoc = i;

					if (startSegWithKnownLoc > 0 || !(f->pageFlag & PAGEFLAG_continued_packet))
						break;

					// (untested) the final packet begins on an earlier page
					if (!NkGoToPageBefore(f, pageStart))
						goto error;

					pageStart = NkVorbisGetFileOffset(f);
					if (!NkStartPage(f))
						goto error;
					endPos = f->segmentCount - 1;
				}

				// prepare to start decoding
				f->currentLocValid = false;
				f->lastSeg = false;
				f->validBits = 0;
				f->packetBytes = 0;
				f->bytesInSeg = 0;
				f->previousLength = 0;
				f->nextSeg = startSegWithKnownLoc;

				for (i = 0; i < startSegWithKnownLoc; i++)
					NkSkip(f, f->segments[i]);

				// start decoding (optimizable - this frame is generally discarded)
				if (!NkVorbisPumpFirstFrame(f))
					return 0;
				if (f->currentLoc > sampleNumber)
					return error(f, NK_VorbisError_Seek_Failed);
				return 1;

			error:
				// try to restore the file to a valid state
				NkVorbisSeekStart(f);
				return error(f, NK_VorbisError_Seek_Failed);
			}

			// the same as NkVorbisDecodeInitial, but without advancing
			static int32 NkPeekDecodeInitial(NkVorbisDecoder *f, int32 *pLeftStart, int32 *pLeftEnd, int32 *pRightStart,
											 int32 *pRightEnd, int32 *mode) {
				int32 bitsRead, bytesRead;

				if (!NkVorbisDecodeInitial(f, pLeftStart, pLeftEnd, pRightStart, pRightEnd, mode))
					return 0;

				// either 1 or 2 bytes were read, figure out which so we can rewind
				bitsRead = 1 + NkIlog(f->modeCount - 1);
				if (f->modeConfig[*mode].blockflag)
					bitsRead += 2;
				bytesRead = (bitsRead + 7) / 8;

				f->bytesInSeg += bytesRead;
				f->packetBytes -= bytesRead;
				NkSkip(f, -bytesRead);
				if (f->nextSeg == -1)
					f->nextSeg = f->segmentCount - 1;
				else
					f->nextSeg--;
				f->validBits = 0;

				return 1;
			}

			int32 NkVorbisSeekFrame(NkVorbisDecoder *f, uint32 sampleNumber) {
				uint32 maxFrameSamples;

				if (IS_PUSH_MODE(f))
					return error(f, NK_VorbisError_Invalid_API_Mixing);

				// fast page-level search
				if (!NkSeekToSampleCoarse(f, sampleNumber))
					return 0;

				assert(f->currentLocValid);
				assert(f->currentLoc <= sampleNumber);

				// linear search for the relevant packet
				maxFrameSamples = (f->blocksize1 * 3 - f->blocksize0) >> 2;
				while (f->currentLoc < sampleNumber) {
					int32 leftStart, leftEnd, rightStart, rightEnd, mode, frameSamples;
					if (!NkPeekDecodeInitial(f, &leftStart, &leftEnd, &rightStart, &rightEnd, &mode))
						return error(f, NK_VorbisError_Seek_Failed);
					// calculate the number of samples returned by the next frame
					frameSamples = rightStart - leftStart;
					if (f->currentLoc + frameSamples > sampleNumber) {
						return 1; // the next frame will contain the sample
					} else if (f->currentLoc + frameSamples + maxFrameSamples > sampleNumber) {
						// there's a chance the frame after this could contain the sample
						NkVorbisPumpFirstFrame(f);
					} else {
						// this frame is too early to be relevant
						f->currentLoc += frameSamples;
						f->previousLength = 0;
						NkMaybeStartPacket(f);
						NkFlushPacket(f);
					}
				}
				// the next frame should start with the sample
				if (f->currentLoc != sampleNumber)
					return error(f, NK_VorbisError_Seek_Failed);
				return 1;
			}

			int32 NkVorbisSeek(NkVorbisDecoder *f, uint32 sampleNumber) {
				if (!NkVorbisSeekFrame(f, sampleNumber))
					return 0;

				if (sampleNumber != f->currentLoc) {
					int32 n;
					uint32 frameStart = f->currentLoc;
					NkVorbisGetFrameFloat(f, &n, NULL);
					assert(sampleNumber > frameStart);
					assert(f->channelBufferStart + (int32)(sampleNumber - frameStart) <= f->channelBufferEnd);
					f->channelBufferStart += (sampleNumber - frameStart);
				}

				return 1;
			}

			int32 NkVorbisSeekStart(NkVorbisDecoder *f) {
				if (IS_PUSH_MODE(f)) {
					return error(f, NK_VorbisError_Invalid_API_Mixing);
				}
				NkSetFileOffset(f, f->firstAudioPageOffset);
				f->previousLength = 0;
				f->firstDecode = true;
				f->nextSeg = -1;
				return NkVorbisPumpFirstFrame(f);
			}

			uint32 NkVorbisStreamLengthInSamples(NkVorbisDecoder *f) {
				uint32 restoreOffset, previousSafe;
				uint32 end, lastPageLoc;

				if (IS_PUSH_MODE(f))
					return error(f, NK_VorbisError_Invalid_API_Mixing);
				if (!f->totalSamples) {
					uint32 last;
					uint32 lo, hi;
					char header[6];

					// first, store the current decode position so we can restore it
					restoreOffset = NkVorbisGetFileOffset(f);

					// now we want to seek back 64K from the end (the last page must
					// be at most a little less than 64K, but let's allow a little slop)
					if (f->streamLen >= 65536 && f->streamLen - 65536 >= f->firstAudioPageOffset)
						previousSafe = f->streamLen - 65536;
					else
						previousSafe = f->firstAudioPageOffset;

					NkSetFileOffset(f, previousSafe);
					// previousSafe is now our candidate 'earliest known place that seeking
					// to will lead to the final page'

					if (!vorbisFindPage(f, &end, &last)) {
						// if we can't find a page, we're hosed!
						f->error = NK_VorbisError_Cant_Find_Last_Page;
						f->totalSamples = 0xffffffff;
						goto done;
					}

					// check if there are more pages
					lastPageLoc = NkVorbisGetFileOffset(f);

					// stop when the lastPage flag is set, not when we reach eof;
					// this allows us to stop int16 of a 'fileSection' end without
					// explicitly checking the length of the section
					while (!last) {
						NkSetFileOffset(f, end);
						if (!vorbisFindPage(f, &end, &last)) {
							// the last page we found didn't have the 'last page' flag
							// set. whoops!
							break;
						}
						// previousSafe = lastPageLoc+1; // NOTE: not used after this point, but note for debugging
						lastPageLoc = NkVorbisGetFileOffset(f);
					}

					NkSetFileOffset(f, lastPageLoc);

					// parse the header
					NkGetn(f, (uint8 *)header, 6);
					// extract the absolute granule position
					lo = get32(f);
					hi = get32(f);
					if (lo == 0xffffffff && hi == 0xffffffff) {
						f->error = NK_VorbisError_Cant_Find_Last_Page;
						f->totalSamples = SAMPLE_unknown;
						goto done;
					}
					if (hi)
						lo = 0xfffffffe; // saturate
					f->totalSamples = lo;

					f->pLast.pageStart = lastPageLoc;
					f->pLast.pageEnd = end;
					f->pLast.lastDecodedSample = lo;

				done:
					NkSetFileOffset(f, restoreOffset);
				}
				return f->totalSamples == SAMPLE_unknown ? 0 : f->totalSamples;
			}

			float32 NkVorbisStreamLengthInSeconds(NkVorbisDecoder *f) {
				return NkVorbisStreamLengthInSamples(f) / (float32)f->sampleRate;
			}

			int32 NkVorbisGetFrameFloat(NkVorbisDecoder *f, int32 *channels, float32 ***output) {
				int32 len, right, left, i;
				if (IS_PUSH_MODE(f))
					return error(f, NK_VorbisError_Invalid_API_Mixing);

				if (!NkVorbisDecodePacket(f, &len, &left, &right)) {
					f->channelBufferStart = f->channelBufferEnd = 0;
					return 0;
				}

				len = NkVorbisFinishFrame(f, len, left, right);
				for (i = 0; i < f->channels; ++i)
					f->outputs[i] = f->channelBuffers[i] + left;

				f->channelBufferStart = left;
				f->channelBufferEnd = left + len;

				if (channels)
					*channels = f->channels;
				if (output)
					*output = f->outputs;
				return len;
			}

#ifndef NK_VORBIS_NO_STDIO

			NkVorbisDecoder *NkVorbisOpenFileSection(FILE *file, int32 closeOnFree, int32 *error,
													 const NkVorbisAllocator *alloc, uint32 length) {
				NkVorbisDecoder *f, p;
				NkVorbisInit(&p, alloc);
				p.f = file;
				p.fStart = (uint32)ftell(file);
				p.streamLen = length;
				p.closeOnFree = closeOnFree;
				if (NkStartDecoder(&p)) {
					f = NkVorbisAlloc(&p);
					if (f) {
						*f = p;
						NkVorbisPumpFirstFrame(f);
						return f;
					}
				}
				if (error)
					*error = p.error;
				NkVorbisDeinit(&p);
				return NULL;
			}

			NkVorbisDecoder *NkVorbisOpenFile(FILE *file, int32 closeOnFree, int32 *error,
											  const NkVorbisAllocator *alloc) {
				uint32 len, start;
				start = (uint32)ftell(file);
				fseek(file, 0, SEEK_END);
				len = (uint32)(ftell(file) - start);
				fseek(file, start, SEEK_SET);
				return NkVorbisOpenFileSection(file, closeOnFree, error, alloc, len);
			}

			NkVorbisDecoder *NkVorbisOpenFilename(const char *filename, int32 *error, const NkVorbisAllocator *alloc) {
				FILE *f;
#if defined(NKENTSEU_PLATFORM_WINDOWS) && defined(__STDC_WANT_SECURE_LIB__)
				if (0 != fopenS(&f, filename, "rb"))
					f = NULL;
#else
				f = fopen(filename, "rb");
#endif
				if (f)
					return NkVorbisOpenFile(f, true, error, alloc);
				if (error)
					*error = NK_VorbisError_File_Open_Failure;
				return NULL;
			}
#endif // NK_VORBIS_NO_STDIO

			NkVorbisDecoder *NkVorbisOpenMemory(const uint8 *data, int32 len, int32 *error,
												const NkVorbisAllocator *alloc) {
				NkVorbisDecoder *f, p;
				if (!data) {
					if (error)
						*error = NK_VorbisError_Unexpected_EOF;
					return NULL;
				}
				NkVorbisInit(&p, alloc);
				p.stream = (uint8 *)data;
				p.streamEnd = (uint8 *)data + len;
				p.streamStart = (uint8 *)p.stream;
				p.streamLen = len;
				p.pushMode = false;
				if (NkStartDecoder(&p)) {
					f = NkVorbisAlloc(&p);
					if (f) {
						*f = p;
						NkVorbisPumpFirstFrame(f);
						if (error)
							*error = NK_VorbisError_No_Error;
						return f;
					}
				}
				if (error)
					*error = p.error;
				NkVorbisDeinit(&p);
				return NULL;
			}

#ifndef NK_VORBIS_NO_INTEGER_CONVERSION
#define PLAYBACK_MONO 1
#define PLAYBACK_LEFT 2
#define PLAYBACK_RIGHT 4

#define L (PLAYBACK_LEFT | PLAYBACK_MONO)
#define C (PLAYBACK_LEFT | PLAYBACK_RIGHT | PLAYBACK_MONO)
#define R (PLAYBACK_RIGHT | PLAYBACK_MONO)

			static int8 channelPosition[7][6] = {
				{0}, {C}, {L, R}, {L, C, R}, {L, R, L, R}, {L, C, R, L, R}, {L, C, R, L, R, C},
			};

#ifndef NK_VORBIS_NO_FAST_SCALED_FLOAT
			typedef union {
					float32 f;
					int32 i;
			} floatConv;

			typedef char NkVorbisFloatSizeTest[sizeof(float32) == 4 && sizeof(int32) == 4];
#define FASTDEF(x) floatConv x
// add (1<<23) to convert to int32, then divide by 2^SHIFT, then add 0.5/2^SHIFT to round
#define MAGIC(SHIFT) (1.5f * (1 << (23 - SHIFT)) + 0.5f / (1 << SHIFT))
#define ADDEND(SHIFT) (((150 - SHIFT) << 23) + (1 << 22))
#define FAST_SCALED_FLOAT_TO_INT(temp, x, s) (temp.f = (x) + MAGIC(s), temp.i - ADDEND(s))
#define checkEndianness()
#else
#define FAST_SCALED_FLOAT_TO_INT(temp, x, s) ((int32)((x) * (1 << (s))))
#define checkEndianness()
#define FASTDEF(x)
#endif

			static void NkCopySamples(int16 *dest, float32 *src, int32 len) {
				int32 i;
				checkEndianness();
				for (i = 0; i < len; ++i) {
					FASTDEF(temp);
					int32 v = FAST_SCALED_FLOAT_TO_INT(temp, src[i], 15);
					if ((uint32)(v + 32768) > 65535)
						v = v < 0 ? -32768 : 32767;
					dest[i] = v;
				}
			}

			static void NkComputeSamples(int32 mask, int16 *output, int32 numC, float32 **data, int32 dOffset,
										 int32 len) {
#define NK_VORBIS_BUFFER_SIZE 32
				float32 buffer[NK_VORBIS_BUFFER_SIZE];
				int32 i, j, o, n = NK_VORBIS_BUFFER_SIZE;
				checkEndianness();
				for (o = 0; o < len; o += NK_VORBIS_BUFFER_SIZE) {
					memset(buffer, 0, sizeof(buffer));
					if (o + n > len)
						n = len - o;
					for (j = 0; j < numC; ++j) {
						if (channelPosition[numC][j] & mask) {
							for (i = 0; i < n; ++i)
								buffer[i] += data[j][dOffset + o + i];
						}
					}
					for (i = 0; i < n; ++i) {
						FASTDEF(temp);
						int32 v = FAST_SCALED_FLOAT_TO_INT(temp, buffer[i], 15);
						if ((uint32)(v + 32768) > 65535)
							v = v < 0 ? -32768 : 32767;
						output[o + i] = v;
					}
				}
#undef NK_VORBIS_BUFFER_SIZE
			}

			static void NkComputeStereoSamples(int16 *output, int32 numC, float32 **data, int32 dOffset, int32 len) {
#define NK_VORBIS_BUFFER_SIZE 32
				float32 buffer[NK_VORBIS_BUFFER_SIZE];
				int32 i, j, o, n = NK_VORBIS_BUFFER_SIZE >> 1;
				// o is the offset in the source data
				checkEndianness();
				for (o = 0; o < len; o += NK_VORBIS_BUFFER_SIZE >> 1) {
					// o2 is the offset in the output data
					int32 o2 = o << 1;
					memset(buffer, 0, sizeof(buffer));
					if (o + n > len)
						n = len - o;
					for (j = 0; j < numC; ++j) {
						int32 m = channelPosition[numC][j] & (PLAYBACK_LEFT | PLAYBACK_RIGHT);
						if (m == (PLAYBACK_LEFT | PLAYBACK_RIGHT)) {
							for (i = 0; i < n; ++i) {
								buffer[i * 2 + 0] += data[j][dOffset + o + i];
								buffer[i * 2 + 1] += data[j][dOffset + o + i];
							}
						} else if (m == PLAYBACK_LEFT) {
							for (i = 0; i < n; ++i) {
								buffer[i * 2 + 0] += data[j][dOffset + o + i];
							}
						} else if (m == PLAYBACK_RIGHT) {
							for (i = 0; i < n; ++i) {
								buffer[i * 2 + 1] += data[j][dOffset + o + i];
							}
						}
					}
					for (i = 0; i < (n << 1); ++i) {
						FASTDEF(temp);
						int32 v = FAST_SCALED_FLOAT_TO_INT(temp, buffer[i], 15);
						if ((uint32)(v + 32768) > 65535)
							v = v < 0 ? -32768 : 32767;
						output[o2 + i] = v;
					}
				}
#undef NK_VORBIS_BUFFER_SIZE
			}

			static void NkConvertSamplesShort(int32 bufC, int16 **buffer, int32 bOffset, int32 dataC, float32 **data,
											  int32 dOffset, int32 samples) {
				int32 i;
				if (bufC != dataC && bufC <= 2 && dataC <= 6) {
					static int32 channelSelector[3][2] = {{0}, {PLAYBACK_MONO}, {PLAYBACK_LEFT, PLAYBACK_RIGHT}};
					for (i = 0; i < bufC; ++i)
						NkComputeSamples(channelSelector[bufC][i], buffer[i] + bOffset, dataC, data, dOffset, samples);
				} else {
					int32 limit = bufC < dataC ? bufC : dataC;
					for (i = 0; i < limit; ++i)
						NkCopySamples(buffer[i] + bOffset, data[i] + dOffset, samples);
					for (; i < bufC; ++i)
						memset(buffer[i] + bOffset, 0, sizeof(int16) * samples);
				}
			}

			int32 NkVorbisGetFrameShort(NkVorbisDecoder *f, int32 numC, int16 **buffer, int32 numSamples) {
				float32 **output = NULL;
				int32 len = NkVorbisGetFrameFloat(f, NULL, &output);
				if (len > numSamples)
					len = numSamples;
				if (len)
					NkConvertSamplesShort(numC, buffer, 0, f->channels, output, 0, len);
				return len;
			}

			static void NkConvertChannelsShortInterleaved(int32 bufC, int16 *buffer, int32 dataC, float32 **data,
														  int32 dOffset, int32 len) {
				int32 i;
				checkEndianness();
				if (bufC != dataC && bufC <= 2 && dataC <= 6) {
					assert(bufC == 2);
					for (i = 0; i < bufC; ++i)
						NkComputeStereoSamples(buffer, dataC, data, dOffset, len);
				} else {
					int32 limit = bufC < dataC ? bufC : dataC;
					int32 j;
					for (j = 0; j < len; ++j) {
						for (i = 0; i < limit; ++i) {
							FASTDEF(temp);
							float32 f = data[i][dOffset + j];
							int32 v = FAST_SCALED_FLOAT_TO_INT(temp, f, 15); // data[i][dOffset+j],15);
							if ((uint32)(v + 32768) > 65535)
								v = v < 0 ? -32768 : 32767;
							*buffer++ = v;
						}
						for (; i < bufC; ++i)
							*buffer++ = 0;
					}
				}
			}

			int32 NkVorbisGetFrameShortInterleaved(NkVorbisDecoder *f, int32 numC, int16 *buffer, int32 numShorts) {
				float32 **output;
				int32 len;
				if (numC == 1)
					return NkVorbisGetFrameShort(f, numC, &buffer, numShorts);
				len = NkVorbisGetFrameFloat(f, NULL, &output);
				if (len) {
					if (len * numC > numShorts)
						len = numShorts / numC;
					NkConvertChannelsShortInterleaved(numC, buffer, f->channels, output, 0, len);
				}
				return len;
			}

			int32 NkVorbisGetSamplesShortInterleaved(NkVorbisDecoder *f, int32 channels, int16 *buffer,
													 int32 numShorts) {
				float32 **outputs;
				int32 len = numShorts / channels;
				int32 n = 0;
				while (n < len) {
					int32 k = f->channelBufferEnd - f->channelBufferStart;
					if (n + k >= len)
						k = len - n;
					if (k)
						NkConvertChannelsShortInterleaved(channels, buffer, f->channels, f->channelBuffers,
														  f->channelBufferStart, k);
					buffer += k * channels;
					n += k;
					f->channelBufferStart += k;
					if (n == len)
						break;
					if (!NkVorbisGetFrameFloat(f, NULL, &outputs))
						break;
				}
				return n;
			}

			int32 NkVorbisGetSamplesShort(NkVorbisDecoder *f, int32 channels, int16 **buffer, int32 len) {
				float32 **outputs;
				int32 n = 0;
				while (n < len) {
					int32 k = f->channelBufferEnd - f->channelBufferStart;
					if (n + k >= len)
						k = len - n;
					if (k)
						NkConvertSamplesShort(channels, buffer, n, f->channels, f->channelBuffers,
											  f->channelBufferStart, k);
					n += k;
					f->channelBufferStart += k;
					if (n == len)
						break;
					if (!NkVorbisGetFrameFloat(f, NULL, &outputs))
						break;
				}
				return n;
			}

#ifndef NK_VORBIS_NO_STDIO
			int32 NkVorbisDecodeFilename(const char *filename, int32 *channels, int32 *sampleRate, int16 **output) {
				int32 dataLen, offset, total, limit, error;
				int16 *data;
				NkVorbisDecoder *v = NkVorbisOpenFilename(filename, &error, NULL);
				if (v == NULL)
					return -1;
				limit = v->channels * 4096;
				*channels = v->channels;
				if (sampleRate)
					*sampleRate = v->sampleRate;
				offset = dataLen = 0;
				total = limit;
				data = (int16 *)malloc(total * sizeof(*data));
				if (data == NULL) {
					NkVorbisClose(v);
					return -2;
				}
				for (;;) {
					int32 n = NkVorbisGetFrameShortInterleaved(v, v->channels, data + offset, total - offset);
					if (n == 0)
						break;
					dataLen += n;
					offset += n * v->channels;
					if (offset + limit > total) {
						int16 *data2;
						total *= 2;
						data2 = (int16 *)realloc(data, total * sizeof(*data));
						if (data2 == NULL) {
							free(data);
							NkVorbisClose(v);
							return -2;
						}
						data = data2;
					}
				}
				*output = data;
				NkVorbisClose(v);
				return dataLen;
			}
#endif // NO_STDIO

			int32 NkVorbisDecodeMemory(const uint8 *mem, int32 len, int32 *channels, int32 *sampleRate,
									   int16 **output) {
				int32 dataLen, offset, total, limit, error;
				int16 *data;
				NkVorbisDecoder *v = NkVorbisOpenMemory(mem, len, &error, NULL);
				if (v == NULL)
					return -1;
				limit = v->channels * 4096;
				*channels = v->channels;
				if (sampleRate)
					*sampleRate = v->sampleRate;
				offset = dataLen = 0;
				total = limit;
				data = (int16 *)malloc(total * sizeof(*data));
				if (data == NULL) {
					NkVorbisClose(v);
					return -2;
				}
				for (;;) {
					int32 n = NkVorbisGetFrameShortInterleaved(v, v->channels, data + offset, total - offset);
					if (n == 0)
						break;
					dataLen += n;
					offset += n * v->channels;
					if (offset + limit > total) {
						int16 *data2;
						total *= 2;
						data2 = (int16 *)realloc(data, total * sizeof(*data));
						if (data2 == NULL) {
							free(data);
							NkVorbisClose(v);
							return -2;
						}
						data = data2;
					}
				}
				*output = data;
				NkVorbisClose(v);
				return dataLen;
			}
#endif // NK_VORBIS_NO_INTEGER_CONVERSION

			int32 NkVorbisGetSamplesFloatInterleaved(NkVorbisDecoder *f, int32 channels, float32 *buffer,
													 int32 numFloats) {
				float32 **outputs;
				int32 len = numFloats / channels;
				int32 n = 0;
				int32 z = f->channels;
				if (z > channels)
					z = channels;
				while (n < len) {
					int32 i, j;
					int32 k = f->channelBufferEnd - f->channelBufferStart;
					if (n + k >= len)
						k = len - n;
					for (j = 0; j < k; ++j) {
						for (i = 0; i < z; ++i)
							*buffer++ = f->channelBuffers[i][f->channelBufferStart + j];
						for (; i < channels; ++i)
							*buffer++ = 0;
					}
					n += k;
					f->channelBufferStart += k;
					if (n == len)
						break;
					if (!NkVorbisGetFrameFloat(f, NULL, &outputs))
						break;
				}
				return n;
			}

			int32 NkVorbisGetSamplesFloat(NkVorbisDecoder *f, int32 channels, float32 **buffer, int32 numSamples) {
				float32 **outputs;
				int32 n = 0;
				int32 z = f->channels;
				if (z > channels)
					z = channels;
				while (n < numSamples) {
					int32 i;
					int32 k = f->channelBufferEnd - f->channelBufferStart;
					if (n + k >= numSamples)
						k = numSamples - n;
					if (k) {
						for (i = 0; i < z; ++i)
							memcpy(buffer[i] + n, f->channelBuffers[i] + f->channelBufferStart, sizeof(float32) * k);
						for (; i < channels; ++i)
							memset(buffer[i] + n, 0, sizeof(float32) * k);
					}
					n += k;
					f->channelBufferStart += k;
					if (n == numSamples)
						break;
					if (!NkVorbisGetFrameFloat(f, NULL, &outputs))
						break;
				}
				return n;
			}
#endif // NK_VORBIS_NO_PULLDATA_API

