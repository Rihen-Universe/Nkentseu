/**
 * @file NkOGGVorbisCodecBitstream.inl
 * @brief La lecture du flux Ogg Vorbis : octets et mots, recherche et lecture des pages Ogg, segments et paquets,
 *        lecture bit à bit, puis le décodage de Huffman des livres de codes (scalaire, vecteurs, entrelacé).
 * @note Morceau de NkOGGVorbisCodec.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms
 *       nkentseu::audio::vorbis, sous la garde NK_VORBIS_HEADER_ONLY ; il se sert des macros et des fonctions
 *       internes (static) du fichier ; il ne se compile pas seul et ne s'inclut nulle part ailleurs.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#if defined(NK_VORBIS_NO_STDIO)
#define USE_MEMORY(z) true
#else
#define USE_MEMORY(z) ((z)->stream)
#endif

			static uint8 get8(NkVorbisDecoder *z) {
				if (USE_MEMORY(z)) {
					if (z->stream >= z->streamEnd) {
						z->eof = true;
						return 0;
					}
					return *z->stream++;
				}

#ifndef NK_VORBIS_NO_STDIO
				{
					int32 c = fgetc(z->f);
					if (c == EOF) {
						z->eof = true;
						return 0;
					}
					return c;
				}
#endif
			}

			static uint32 get32(NkVorbisDecoder *f) {
				uint32 x;
				x = get8(f);
				x += get8(f) << 8;
				x += get8(f) << 16;
				x += (uint32)get8(f) << 24;
				return x;
			}

			static int32 NkGetn(NkVorbisDecoder *z, uint8 *data, int32 n) {
				if (USE_MEMORY(z)) {
					if (z->stream + n > z->streamEnd) {
						z->eof = 1;
						return 0;
					}
					memcpy(data, z->stream, n);
					z->stream += n;
					return 1;
				}

#ifndef NK_VORBIS_NO_STDIO
				if (fread(data, n, 1, z->f) == 1)
					return 1;
				else {
					z->eof = 1;
					return 0;
				}
#endif
			}

			static void NkSkip(NkVorbisDecoder *z, int32 n) {
				if (USE_MEMORY(z)) {
					z->stream += n;
					if (z->stream >= z->streamEnd)
						z->eof = 1;
					return;
				}
#ifndef NK_VORBIS_NO_STDIO
				{
					int64 x = ftell(z->f);
					fseek(z->f, x + n, SEEK_SET);
				}
#endif
			}

			static int32 NkSetFileOffset(NkVorbisDecoder *f, uint32 loc) {
#ifndef NK_VORBIS_NO_PUSHDATA_API
				if (f->pushMode)
					return 0;
#endif
				f->eof = 0;
				if (USE_MEMORY(f)) {
					// Garde anti-overflow de pointeur heritee de stb_vorbis (vendored) :
					// `streamStart + loc < streamStart` est toujours faux en arithmetique
					// de pointeur definie -> on neutralise le warning sans toucher la logique.
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wtautological-pointer-compare"
#pragma clang diagnostic ignored "-Wtautological-compare"
#endif
					if (f->streamStart + loc >= f->streamEnd || f->streamStart + loc < f->streamStart) {
#if defined(__clang__)
#pragma clang diagnostic pop
#endif
						f->stream = f->streamEnd;
						f->eof = 1;
						return 0;
					} else {
						f->stream = f->streamStart + loc;
						return 1;
					}
				}
#ifndef NK_VORBIS_NO_STDIO
				if (loc + f->fStart < loc || loc >= 0x80000000) {
					loc = 0x7fffffff;
					f->eof = 1;
				} else {
					loc += f->fStart;
				}
				if (!fseek(f->f, loc, SEEK_SET))
					return 1;
				f->eof = 1;
				fseek(f->f, f->fStart, SEEK_END);
				return 0;
#endif
			}

			static uint8 oggPageHeader[4] = {0x4f, 0x67, 0x67, 0x53};

			static int32 NkCapturePattern(NkVorbisDecoder *f) {
				if (0x4f != get8(f))
					return false;
				if (0x67 != get8(f))
					return false;
				if (0x67 != get8(f))
					return false;
				if (0x53 != get8(f))
					return false;
				return true;
			}

#define PAGEFLAG_continued_packet 1
#define PAGEFLAG_first_page 2
#define PAGEFLAG_last_page 4

			static int32 NkStartPageNoCapturepattern(NkVorbisDecoder *f) {
				uint32 loc0, loc1, n;
				if (f->firstDecode && !IS_PUSH_MODE(f)) {
					f->pFirst.pageStart = NkVorbisGetFileOffset(f) - 4;
				}
				// stream structure version
				if (0 != get8(f))
					return error(f, NK_VorbisError_Invalid_Stream_Structure_Version);
				// header flag
				f->pageFlag = get8(f);
				// absolute granule position
				loc0 = get32(f);
				loc1 = get32(f);
				// @TODO: validate loc0,loc1 as valid positions?
				// stream serial number -- vorbis doesn't interleave, so discard
				get32(f);
				// if (f->serial != get32(f)) return error(f, NK_VorbisError_Incorrect_Stream_Serial_Number);
				//  page sequence number
				n = get32(f);
				f->lastPage = n;
				// CRC32
				get32(f);
				// pageSegments
				f->segmentCount = get8(f);
				if (!NkGetn(f, f->segments, f->segmentCount))
					return error(f, NK_VorbisError_Unexpected_EOF);
				// assume we _don't_ know any the sample position of any segments
				f->endSegWithKnownLoc = -2;
				if (loc0 != ~0U || loc1 != ~0U) {
					int32 i;
					// determine which packet is the last one that will complete
					for (i = f->segmentCount - 1; i >= 0; --i)
						if (f->segments[i] < 255)
							break;
					// 'i' is now the index of the _last_ segment of a packet that ends
					if (i >= 0) {
						f->endSegWithKnownLoc = i;
						f->knownLocForPacket = loc0;
					}
				}
				if (f->firstDecode) {
					int32 i, len;
					len = 0;
					for (i = 0; i < f->segmentCount; ++i)
						len += f->segments[i];
					len += 27 + f->segmentCount;
					f->pFirst.pageEnd = f->pFirst.pageStart + len;
					f->pFirst.lastDecodedSample = loc0;
				}
				f->nextSeg = 0;
				return true;
			}

			static int32 NkStartPage(NkVorbisDecoder *f) {
				if (!NkCapturePattern(f))
					return error(f, NK_VorbisError_Missing_Capture_Pattern);
				return NkStartPageNoCapturepattern(f);
			}

			static int32 NkStartPacket(NkVorbisDecoder *f) {
				while (f->nextSeg == -1) {
					if (!NkStartPage(f))
						return false;
					if (f->pageFlag & PAGEFLAG_continued_packet)
						return error(f, NK_VorbisError_Continued_Packet_Flag_Invalid);
				}
				f->lastSeg = false;
				f->validBits = 0;
				f->packetBytes = 0;
				f->bytesInSeg = 0;
				// f->nextSeg is now valid
				return true;
			}

			static int32 NkMaybeStartPacket(NkVorbisDecoder *f) {
				if (f->nextSeg == -1) {
					int32 x = get8(f);
					if (f->eof)
						return false; // EOF at page boundary is not an error!
					if (0x4f != x)
						return error(f, NK_VorbisError_Missing_Capture_Pattern);
					if (0x67 != get8(f))
						return error(f, NK_VorbisError_Missing_Capture_Pattern);
					if (0x67 != get8(f))
						return error(f, NK_VorbisError_Missing_Capture_Pattern);
					if (0x53 != get8(f))
						return error(f, NK_VorbisError_Missing_Capture_Pattern);
					if (!NkStartPageNoCapturepattern(f))
						return false;
					if (f->pageFlag & PAGEFLAG_continued_packet) {
						// set up enough state that we can read this packet if we want,
						// e.g. during recovery
						f->lastSeg = false;
						f->bytesInSeg = 0;
						return error(f, NK_VorbisError_Continued_Packet_Flag_Invalid);
					}
				}
				return NkStartPacket(f);
			}

			static int32 NkNextSegment(NkVorbisDecoder *f) {
				int32 len;
				if (f->lastSeg)
					return 0;
				if (f->nextSeg == -1) {
					f->lastSegWhich = f->segmentCount - 1; // in case NkStartPage fails
					if (!NkStartPage(f)) {
						f->lastSeg = 1;
						return 0;
					}
					if (!(f->pageFlag & PAGEFLAG_continued_packet))
						return error(f, NK_VorbisError_Continued_Packet_Flag_Invalid);
				}
				len = f->segments[f->nextSeg++];
				if (len < 255) {
					f->lastSeg = true;
					f->lastSegWhich = f->nextSeg - 1;
				}
				if (f->nextSeg >= f->segmentCount)
					f->nextSeg = -1;
				assert(f->bytesInSeg == 0);
				f->bytesInSeg = len;
				return len;
			}

#define EOP (-1)
#define INVALID_BITS (-1)

			static int32 NkGet8PacketRaw(NkVorbisDecoder *f) {
				if (!f->bytesInSeg) { // CLANG!
					if (f->lastSeg)
						return EOP;
					else if (!NkNextSegment(f))
						return EOP;
				}
				assert(f->bytesInSeg > 0);
				--f->bytesInSeg;
				++f->packetBytes;
				return get8(f);
			}

			static int32 NkGet8Packet(NkVorbisDecoder *f) {
				int32 x = NkGet8PacketRaw(f);
				f->validBits = 0;
				return x;
			}

			static int32 NkGet32Packet(NkVorbisDecoder *f) {
				uint32 x;
				x = NkGet8Packet(f);
				x += NkGet8Packet(f) << 8;
				x += NkGet8Packet(f) << 16;
				x += (uint32)NkGet8Packet(f) << 24;
				return x;
			}

			static void NkFlushPacket(NkVorbisDecoder *f) {
				while (NkGet8PacketRaw(f) != EOP)
					;
			}

			// @OPTIMIZE: this is the secondary bit decoder, so it's probably not as important
			// as the huffman decoder?
			static uint32 getBits(NkVorbisDecoder *f, int32 n) {
				uint32 z;

				if (f->validBits < 0)
					return 0;
				if (f->validBits < n) {
					if (n > 24) {
						// the accumulator technique below would not work correctly in this case
						z = getBits(f, 24);
						z += getBits(f, n - 24) << 24;
						return z;
					}
					if (f->validBits == 0)
						f->acc = 0;
					while (f->validBits < n) {
						int32 z = NkGet8PacketRaw(f);
						if (z == EOP) {
							f->validBits = INVALID_BITS;
							return 0;
						}
						f->acc += z << f->validBits;
						f->validBits += 8;
					}
				}

				assert(f->validBits >= n);
				z = f->acc & ((1 << n) - 1);
				f->acc >>= n;
				f->validBits -= n;
				return z;
			}

			// @OPTIMIZE: primary accumulator for huffman
			// expand the buffer to as many bits as possible without reading off end of packet
			// it might be nice to allow f->validBits and f->acc to be stored in registers,
			// e.g. cache them locally and decode locally
			static NKENTSEU_FORCE_INLINE void NkPrepHuffman(NkVorbisDecoder *f) {
				if (f->validBits <= 24) {
					if (f->validBits == 0)
						f->acc = 0;
					do {
						int32 z;
						if (f->lastSeg && !f->bytesInSeg)
							return;
						z = NkGet8PacketRaw(f);
						if (z == EOP)
							return;
						f->acc += (uint32)z << f->validBits;
						f->validBits += 8;
					} while (f->validBits <= 24);
				}
			}

			enum { NK_VORBIS_PACKET_ID = 1, NK_VORBIS_PACKET_COMMENT = 3, NK_VORBIS_PACKET_SETUP = 5 };

			static int32 NkCodebookDecodeScalarRaw(NkVorbisDecoder *f, NkCodebook *c) {
				int32 i;
				NkPrepHuffman(f);

				if (c->codewords == NULL && c->sortedCodewords == NULL)
					return -1;

				// cases to use binary search: sortedCodewords && !c->codewords
				//                             sortedCodewords && c->entries > 8
				if (c->entries > 8 ? c->sortedCodewords != NULL : !c->codewords) {
					// binary search
					uint32 code = NkBitReverse(f->acc);
					int32 x = 0, n = c->sortedEntries, len;

					while (n > 1) {
						// invariant: sc[x] <= code < sc[x+n]
						int32 m = x + (n >> 1);
						if (c->sortedCodewords[m] <= code) {
							x = m;
							n -= (n >> 1);
						} else {
							n >>= 1;
						}
					}
					// x is now the sorted index
					if (!c->sparse)
						x = c->sortedValues[x];
					// x is now sorted index if sparse, or symbol otherwise
					len = c->codewordLengths[x];
					if (f->validBits >= len) {
						f->acc >>= len;
						f->validBits -= len;
						return x;
					}

					f->validBits = 0;
					return -1;
				}

				// if small, linear search
				assert(!c->sparse);
				for (i = 0; i < c->entries; ++i) {
					if (c->codewordLengths[i] == NO_CODE)
						continue;
					if (c->codewords[i] == (f->acc & ((1 << c->codewordLengths[i]) - 1))) {
						if (f->validBits >= c->codewordLengths[i]) {
							f->acc >>= c->codewordLengths[i];
							f->validBits -= c->codewordLengths[i];
							return i;
						}
						f->validBits = 0;
						return -1;
					}
				}

				error(f, NK_VorbisError_Invalid_Stream);
				f->validBits = 0;
				return -1;
			}

#ifndef NK_VORBIS_NO_INLINE_DECODE

#define DECODE_RAW(var, f, c)                                                                                          \
	if (f->validBits < NK_VORBIS_FAST_HUFFMAN_LENGTH)                                                                  \
		NkPrepHuffman(f);                                                                                              \
	var = f->acc & FAST_HUFFMAN_TABLE_MASK;                                                                            \
	var = c->fastHuffman[var];                                                                                         \
	if (var >= 0) {                                                                                                    \
		int32 n = c->codewordLengths[var];                                                                             \
		f->acc >>= n;                                                                                                  \
		f->validBits -= n;                                                                                             \
		if (f->validBits < 0) {                                                                                        \
			f->validBits = 0;                                                                                          \
			var = -1;                                                                                                  \
		}                                                                                                              \
	} else {                                                                                                           \
		var = NkCodebookDecodeScalarRaw(f, c);                                                                         \
	}

#else

			static int32 NkCodebookDecodeScalar(NkVorbisDecoder *f, NkCodebook *c) {
				int32 i;
				if (f->validBits < NK_VORBIS_FAST_HUFFMAN_LENGTH)
					NkPrepHuffman(f);
				// fast huffman table lookup
				i = f->acc & FAST_HUFFMAN_TABLE_MASK;
				i = c->fastHuffman[i];
				if (i >= 0) {
					f->acc >>= c->codewordLengths[i];
					f->validBits -= c->codewordLengths[i];
					if (f->validBits < 0) {
						f->validBits = 0;
						return -1;
					}
					return i;
				}
				return NkCodebookDecodeScalarRaw(f, c);
			}

#define DECODE_RAW(var, f, c) var = NkCodebookDecodeScalar(f, c);

#endif

#define DECODE(var, f, c)                                                                                              \
	DECODE_RAW(var, f, c)                                                                                              \
	if (c->sparse)                                                                                                     \
		var = c->sortedValues[var];

#ifndef NK_VORBIS_DIVIDES_IN_CODEBOOK
#define DECODE_VQ(var, f, c) DECODE_RAW(var, f, c)
#else
#define DECODE_VQ(var, f, c) DECODE(var, f, c)
#endif

// CODEBOOK_ELEMENT_FAST is an optimization for the CODEBOOK_FLOATS case
// where we avoid one addition
#define CODEBOOK_ELEMENT(c, off) (c->multiplicands[off])
#define CODEBOOK_ELEMENT_FAST(c, off) (c->multiplicands[off])
#define CODEBOOK_ELEMENT_BASE(c) (0)

			static int32 NkCodebookDecodeStart(NkVorbisDecoder *f, NkCodebook *c) {
				int32 z = -1;

				// type 0 is only legal in a scalar context
				if (c->lookupType == 0)
					error(f, NK_VorbisError_Invalid_Stream);
				else {
					DECODE_VQ(z, f, c);
					if (c->sparse)
						assert(z < c->sortedEntries);
					if (z < 0) { // check for EOP
						if (!f->bytesInSeg)
							if (f->lastSeg)
								return z;
						error(f, NK_VorbisError_Invalid_Stream);
					}
				}
				return z;
			}

			static int32 NkCodebookDecode(NkVorbisDecoder *f, NkCodebook *c, float32 *output, int32 len) {
				int32 i, z = NkCodebookDecodeStart(f, c);
				if (z < 0)
					return false;
				if (len > c->dimensions)
					len = c->dimensions;

#ifdef NK_VORBIS_DIVIDES_IN_CODEBOOK
				if (c->lookupType == 1) {
					float32 last = CODEBOOK_ELEMENT_BASE(c);
					int32 div = 1;
					for (i = 0; i < len; ++i) {
						int32 off = (z / div) % c->lookupValues;
						float32 val = CODEBOOK_ELEMENT_FAST(c, off) + last;
						output[i] += val;
						if (c->sequenceP)
							last = val + c->minimumValue;
						div *= c->lookupValues;
					}
					return true;
				}
#endif

				z *= c->dimensions;
				if (c->sequenceP) {
					float32 last = CODEBOOK_ELEMENT_BASE(c);
					for (i = 0; i < len; ++i) {
						float32 val = CODEBOOK_ELEMENT_FAST(c, z + i) + last;
						output[i] += val;
						last = val + c->minimumValue;
					}
				} else {
					float32 last = CODEBOOK_ELEMENT_BASE(c);
					for (i = 0; i < len; ++i) {
						output[i] += CODEBOOK_ELEMENT_FAST(c, z + i) + last;
					}
				}

				return true;
			}

			static int32 NkCodebookDecodeStep(NkVorbisDecoder *f, NkCodebook *c, float32 *output, int32 len,
											  int32 step) {
				int32 i, z = NkCodebookDecodeStart(f, c);
				float32 last = CODEBOOK_ELEMENT_BASE(c);
				if (z < 0)
					return false;
				if (len > c->dimensions)
					len = c->dimensions;

#ifdef NK_VORBIS_DIVIDES_IN_CODEBOOK
				if (c->lookupType == 1) {
					int32 div = 1;
					for (i = 0; i < len; ++i) {
						int32 off = (z / div) % c->lookupValues;
						float32 val = CODEBOOK_ELEMENT_FAST(c, off) + last;
						output[i * step] += val;
						if (c->sequenceP)
							last = val;
						div *= c->lookupValues;
					}
					return true;
				}
#endif

				z *= c->dimensions;
				for (i = 0; i < len; ++i) {
					float32 val = CODEBOOK_ELEMENT_FAST(c, z + i) + last;
					output[i * step] += val;
					if (c->sequenceP)
						last = val;
				}

				return true;
			}

			static int32 NkCodebookDecodeDeinterleaveRepeat(NkVorbisDecoder *f, NkCodebook *c, float32 **outputs,
															int32 ch, int32 *cInterP, int32 *pInterP, int32 len,
															int32 totalDecode) {
				int32 cInter = *cInterP;
				int32 pInter = *pInterP;
				int32 i, z, effective = c->dimensions;

				// type 0 is only legal in a scalar context
				if (c->lookupType == 0)
					return error(f, NK_VorbisError_Invalid_Stream);

				while (totalDecode > 0) {
					float32 last = CODEBOOK_ELEMENT_BASE(c);
					DECODE_VQ(z, f, c);
#ifndef NK_VORBIS_DIVIDES_IN_CODEBOOK
					assert(!c->sparse || z < c->sortedEntries);
#endif
					if (z < 0) {
						if (!f->bytesInSeg)
							if (f->lastSeg)
								return false;
						return error(f, NK_VorbisError_Invalid_Stream);
					}

					// if this will take us off the end of the buffers, stop int16!
					// we check by computing the length of the virtual interleaved
					// buffer (len*ch), our current offset within it (pInter*ch)+(cInter),
					// and the length we'll be using (effective)
					if (cInter + pInter * ch + effective > len * ch) {
						effective = len * ch - (pInter * ch - cInter);
					}

#ifdef NK_VORBIS_DIVIDES_IN_CODEBOOK
					if (c->lookupType == 1) {
						int32 div = 1;
						for (i = 0; i < effective; ++i) {
							int32 off = (z / div) % c->lookupValues;
							float32 val = CODEBOOK_ELEMENT_FAST(c, off) + last;
							if (outputs[cInter])
								outputs[cInter][pInter] += val;
							if (++cInter == ch) {
								cInter = 0;
								++pInter;
							}
							if (c->sequenceP)
								last = val;
							div *= c->lookupValues;
						}
					} else
#endif
					{
						z *= c->dimensions;
						if (c->sequenceP) {
							for (i = 0; i < effective; ++i) {
								float32 val = CODEBOOK_ELEMENT_FAST(c, z + i) + last;
								if (outputs[cInter])
									outputs[cInter][pInter] += val;
								if (++cInter == ch) {
									cInter = 0;
									++pInter;
								}
								last = val;
							}
						} else {
							for (i = 0; i < effective; ++i) {
								float32 val = CODEBOOK_ELEMENT_FAST(c, z + i) + last;
								if (outputs[cInter])
									outputs[cInter][pInter] += val;
								if (++cInter == ch) {
									cInter = 0;
									++pInter;
								}
							}
						}
					}

					totalDecode -= effective;
				}
				*cInterP = cInter;
				*pInterP = pInter;
				return true;
			}
