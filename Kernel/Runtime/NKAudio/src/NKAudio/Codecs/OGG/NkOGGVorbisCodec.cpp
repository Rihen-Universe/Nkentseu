/**
 * @file NkOGGVorbisCodec.cpp
 * @brief Decodeur OGG Vorbis pour Nkentseu (float32 interleaved).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

/**
 * @Description
 *  Decodeur complet du format Ogg Vorbis (.ogg). Pipeline :
 *   1. Parser Ogg pages (sync, segments, multi-page packets)
 *   2. Vorbis identification + comment + setup headers
 *   3. Audio packets : mode -> floor curve -> residue -> IMDCT -> overlap-add
 *  Decode -> NkAudioSample (float32 interleaved, compatible NkAudioLoader::Free).
 *
 * @Reference
 *  Spec Vorbis I : https://www.xiph.org/vorbis/doc/Vorbis_I_spec.html
 *
 * @MultiPlatform
 *  100% C++17 standard. Aucune dependance OS, aucune syscall.
 *  Compile identique sur Windows / Linux / macOS / iOS / Android / Web.
 *
 * @ThreadSafety
 *  Une instance de NkVorbisDecoder n'est pas thread-safe. Pour decoder
 *  plusieurs flux en parallele, creer plusieurs instances independantes.
 */

#include "NKAudio/Codecs/OGG/NkOGGVorbisCodec.h"
#include "NKCore/NkTypes.h"
#include "NKCore/NkMacros.h"
#include "NKCore/Assert/NkAssert.h"
#include "NKPlatform/NkArchDetect.h"
#include "NKPlatform/NkPlatformDetect.h"
#include "NKPlatform/NkCompilerDetect.h"
#include "NKPlatform/NkEndianness.h"
#include "NKPlatform/NkPlatformInline.h"
#include "NKMemory/NkAllocator.h"
#include <climits> // UINT_MAX (non transitivement inclus par OHOS clang)
#include "NKLogger/NkLog.h"
#include <cstring>

// Remappe `assert` du code Vorbis vers NKENTSEU_ASSERT (assert Nkentseu unifie).
#define assert(cond) NKENTSEU_ASSERT(cond)

// Importer les types primitifs Nkentseu au scope global pour stbVorbis (qui
// utilise int8/int16/int32, uint8/uint16/uint32, float32/float64 sans qualifier).
using ::nkentseu::float32;
using ::nkentseu::float64;
using ::nkentseu::int16;
using ::nkentseu::int32;
using ::nkentseu::int64;
using ::nkentseu::int8;
using ::nkentseu::uint16;
using ::nkentseu::uint32;
using ::nkentseu::uint64;
using ::nkentseu::uint8;
using ::nkentseu::usize;

// Configuration interne du decodeur Vorbis.
#define NK_VORBIS_NO_STDIO 1
#define NK_VORBIS_NO_PUSHDATA_API 1

// ═════════════════════════════════════════════════════════════════════════════
//  Decodeur Vorbis Nkentseu - implementation interne (namespace vorbis)
//
//  Limitations connues :
//   - NkFloor 0 (LSP, deprecated 2004) non supporte
//   - Sample positions 32 bits (max seek ~6 heures a 192 kHz)
//   - Concat de plusieurs streams Vorbis non supporte
// ═════════════════════════════════════════════════════════════════════════════

#ifndef NK_VORBIS_DECODER_HEADER_H
#define NK_VORBIS_DECODER_HEADER_H

#if defined(NK_VORBIS_NO_CRT) && !defined(NK_VORBIS_NO_STDIO)
#define NK_VORBIS_NO_STDIO 1
#endif

#ifndef NK_VORBIS_NO_STDIO
#include <stdio.h>
#endif

namespace nkentseu {
	namespace audio {
		namespace vorbis {

			///////////   THREAD SAFETY

			// Individual NkVorbisDecoder* handles are not thread-safe; you cannot decode from
			// them from multiple threads at the same time. However, you can have multiple
			// NkVorbisDecoder* handles and decode from them independently in multiple thrads.

			///////////   MEMORY ALLOCATION

			// normally NkVorbisDecoder uses malloc() to allocate memory at startup,
			// and alloca() to allocate temporary memory during a frame on the
			// stack. (Memory consumption will depend on the amount of setup
			// data in the file and how you set the compile flags for speed
			// vs. size. In my test files the maximal-size usage is ~150KB.)
			//
			// You can modify the wrapper functions in the source (NkSetupMalloc,
			// NkSetupTempMalloc, tempMalloc) to change this behavior, or you
			// can use a simpler allocation model: you pass in a buffer from
			// which NkVorbisDecoder will allocate _all_ its memory (including the
			// temp memory). "open" may fail with a NK_VorbisError_Out_Of_Memory if you
			// do not pass in enough data; there is no way to determine how
			// much you do need except to succeed (at which point you can
			// query getInfo to find the exact amount required. yes I know
			// this is lame).
			//
			// If you pass in a non-NULL buffer of the type below, allocation
			// will occur from it as described above. Otherwise just pass NULL
			// to use malloc()/alloca()

			typedef struct {
					char *allocBuffer;
					int32 allocBufferLengthInBytes;
			} NkVorbisAllocator;

			///////////   FUNCTIONS USEABLE WITH ALL INPUT MODES

			typedef struct NkVorbisDecoder NkVorbisDecoder;

			typedef struct {
					uint32 sampleRate;
					int32 channels;

					uint32 setupMemoryRequired;
					uint32 setupTempMemoryRequired;
					uint32 tempMemoryRequired;

					int32 maxFrameSize;
			} NkVorbisInfo;

			typedef struct {
					char *vendor;

					int32 commentListLength;
					char **commentList;
			} NkVorbisComment;

			// get general information about the file
			extern NkVorbisInfo NkVorbisGetInfo(NkVorbisDecoder *f);

			// get ogg comments
			extern NkVorbisComment NkVorbisGetComment(NkVorbisDecoder *f);

			// get the last error detected (clears it, too)
			extern int32 NkVorbisGetError(NkVorbisDecoder *f);

			// close an ogg vorbis file and free all memory in use
			extern void NkVorbisClose(NkVorbisDecoder *f);

			// this function returns the offset (in samples) from the beginning of the
			// file that will be returned by the next decode, if it is known, or -1
			// otherwise. after a flushPushdata() call, this may take a while before
			// it becomes valid again.
			// NOT WORKING YET after a seek with PULLDATA API
			extern int32 NkVorbisGetSampleOffset(NkVorbisDecoder *f);

			// returns the current seek point within the file, or offset from the beginning
			// of the memory buffer. In pushdata mode it returns 0.
			extern uint32 NkVorbisGetFileOffset(NkVorbisDecoder *f);

			///////////   PUSHDATA API

#ifndef NK_VORBIS_NO_PUSHDATA_API

			// this API allows you to get blocks of data from any source and hand
			// them to NkVorbisDecoder. you have to buffer them; NkVorbisDecoder will tell
			// you how much it used, and you have to give it the rest next time;
			// and NkVorbisDecoder may not have enough data to work with and you will
			// need to give it the same data again PLUS more. Note that the Vorbis
			// specification does not bound the size of an individual frame.

			extern NkVorbisDecoder *NkVorbisOpenPushdata(const uint8 *datablock, int32 datablockLengthInBytes,
														 int32 *datablockMemoryConsumedInBytes, int32 *error,
														 const NkVorbisAllocator *allocBuffer);
			// create a vorbis decoder by passing in the initial data block containing
			//    the ogg&vorbis headers (you don't need to do parse them, just provide
			//    the first N bytes of the file--you're told if it's not enough, see below)
			// on success, returns an NkVorbisDecoder *, does not set error, returns the amount of
			//    data parsed/consumed on this call in *datablockMemoryConsumedInBytes;
			// on failure, returns NULL on error and sets *error, does not change *datablockMemoryConsumed
			// if returns NULL and *error is NK_VorbisError_Need_More_Data, then the input block was
			//       incomplete and you need to pass in a larger block from the start of the file

			extern int32
			NkVorbisDecodeFramePushdata(NkVorbisDecoder *f, const uint8 *datablock, int32 datablockLengthInBytes,
										int32 *channels,   // place to write number of float32 * buffers
										float32 ***output, // place to write float32 ** array of float32 * buffers
										int32 *samples	   // place to write number of output samples
			);
			// decode a frame of audio sample data if possible from the passed-in data block
			//
			// return value: number of bytes we used from datablock
			//
			// possible cases:
			//     0 bytes used, 0 samples output (need more data)
			//     N bytes used, 0 samples output (resynching the stream, keep going)
			//     N bytes used, M samples output (one frame of data)
			// note that after opening a file, you will ALWAYS get one N-bytes,0-sample
			// frame, because Vorbis always "discards" the first frame.
			//
			// Note that on resynch, NkVorbisDecoder will rarely consume all of the buffer,
			// instead only datablockLengthInBytes-3 or less. This is because it wants
			// to avoid missing parts of a page header if they cross a datablock boundary,
			// without writing state-machiney code to record a partial detection.
			//
			// The number of channels returned are stored in *channels (which can be
			// NULL--it is always the same as the number of channels reported by
			// getInfo). *output will contain an array of float32* buffers, one per
			// channel. In other words, (*output)[0][0] contains the first sample from
			// the first channel, and (*output)[1][0] contains the first sample from
			// the second channel.
			//
			// *output points into NkVorbisDecoder's internal output buffer storage; these
			// buffers are owned by NkVorbisDecoder and application code should not free
			// them or modify their contents. They are transient and will be overwritten
			// once you ask for more data to get decoded, so be sure to grab any data
			// you need before then.

			extern void NkVorbisFlushPushdata(NkVorbisDecoder *f);
// inform NkVorbisDecoder that your next datablock will not be contiguous with
// previous ones (e.g. you've seeked in the data); future attempts to decode
// frames will cause NkVorbisDecoder to resynchronize (as noted above), and
// once it sees a valid Ogg page (typically 4-8KB, as large as 64KB), it
// will begin decoding the _next_ frame.
//
// if you want to seek using pushdata, you need to seek in your file, then
// call NkVorbisFlushPushdata(), then start calling decoding, then once
// decoding is returning you data, call NkVorbisGetSampleOffset, and
// if you don't like the result, seek your file again and repeat.
#endif

			//////////   PULLING INPUT API

#ifndef NK_VORBIS_NO_PULLDATA_API
			// This API assumes NkVorbisDecoder is allowed to pull data from a source--
			// either a block of memory containing the _entire_ vorbis stream, or a
			// FILE * that you or it create, or possibly some other reading mechanism
			// if you go modify the source to replace the FILE * case with some kind
			// of callback to your code. (But if you don't support seeking, you may
			// just want to go ahead and use pushdata.)

#if !defined(NK_VORBIS_NO_STDIO) && !defined(NK_VORBIS_NO_INTEGER_CONVERSION)
			extern int32 NkVorbisDecodeFilename(const char *filename, int32 *channels, int32 *sampleRate,
												int16 **output);
#endif
#if !defined(NK_VORBIS_NO_INTEGER_CONVERSION)
			extern int32 NkVorbisDecodeMemory(const uint8 *mem, int32 len, int32 *channels, int32 *sampleRate,
											  int16 **output);
#endif
			// decode an entire file and output the data interleaved into a malloc()ed
			// buffer stored in *output. The return value is the number of samples
			// decoded, or -1 if the file could not be opened or was not an ogg vorbis file.
			// When you're done with it, just free() the pointer returned in *output.

			extern NkVorbisDecoder *NkVorbisOpenMemory(const uint8 *data, int32 len, int32 *error,
													   const NkVorbisAllocator *allocBuffer);
			// create an ogg vorbis decoder from an ogg vorbis stream in memory (note
			// this must be the entire stream!). on failure, returns NULL and sets *error

#ifndef NK_VORBIS_NO_STDIO
			extern NkVorbisDecoder *NkVorbisOpenFilename(const char *filename, int32 *error,
														 const NkVorbisAllocator *allocBuffer);
			// create an ogg vorbis decoder from a filename via fopen(). on failure,
			// returns NULL and sets *error (possibly to NK_VorbisError_File_Open_Failure).

			extern NkVorbisDecoder *NkVorbisOpenFile(FILE *f, int32 closeHandleOnClose, int32 *error,
													 const NkVorbisAllocator *allocBuffer);
			// create an ogg vorbis decoder from an open FILE *, looking for a stream at
			// the _current_ seek point (ftell). on failure, returns NULL and sets *error.
			// note that NkVorbisDecoder must "own" this stream; if you seek it in between
			// calls to NkVorbisDecoder, it will become confused. Moreover, if you attempt to
			// perform NkVorbisSeek*() operations on this file, it will assume it
			// owns the _entire_ rest of the file after the start point. Use the next
			// function, NkVorbisOpenFileSection(), to limit it.

			extern NkVorbisDecoder *NkVorbisOpenFileSection(FILE *f, int32 closeHandleOnClose, int32 *error,
															const NkVorbisAllocator *allocBuffer, uint32 len);
// create an ogg vorbis decoder from an open FILE *, looking for a stream at
// the _current_ seek point (ftell); the stream will be of length 'len' bytes.
// on failure, returns NULL and sets *error. note that NkVorbisDecoder must "own"
// this stream; if you seek it in between calls to NkVorbisDecoder, it will become
// confused.
#endif

			extern int32 NkVorbisSeekFrame(NkVorbisDecoder *f, uint32 sampleNumber);
			extern int32 NkVorbisSeek(NkVorbisDecoder *f, uint32 sampleNumber);
			// these functions seek in the Vorbis file to (approximately) 'sampleNumber'.
			// after calling seekFrame(), the next call to getFrame*() will include
			// the specified sample. after calling NkVorbisSeek(), the next call to
			// NkVorbisGetSamples* will start with the specified sample. If you
			// do not need to seek to EXACTLY the target sample when using getSamples*,
			// you can also use seekFrame().

			extern int32 NkVorbisSeekStart(NkVorbisDecoder *f);
			// this function is equivalent to NkVorbisSeek(f,0)

			extern uint32 NkVorbisStreamLengthInSamples(NkVorbisDecoder *f);
			extern float32 NkVorbisStreamLengthInSeconds(NkVorbisDecoder *f);
			// these functions return the total length of the vorbis stream

			extern int32 NkVorbisGetFrameFloat(NkVorbisDecoder *f, int32 *channels, float32 ***output);
			// decode the next frame and return the number of samples. the number of
			// channels returned are stored in *channels (which can be NULL--it is always
			// the same as the number of channels reported by getInfo). *output will
			// contain an array of float32* buffers, one per channel. These outputs will
			// be overwritten on the next call to NkVorbisGetFrame*.
			//
			// You generally should not intermix calls to NkVorbisGetFrame*()
			// and NkVorbisGetSamples*(), since the latter calls the former.

#ifndef NK_VORBIS_NO_INTEGER_CONVERSION
			extern int32 NkVorbisGetFrameShortInterleaved(NkVorbisDecoder *f, int32 numC, int16 *buffer,
														  int32 numShorts);
			extern int32 NkVorbisGetFrameShort(NkVorbisDecoder *f, int32 numC, int16 **buffer, int32 numSamples);
#endif
			// decode the next frame and return the number of *samples* per channel.
			// Note that for interleaved data, you pass in the number of shorts (the
			// size of your array), but the return value is the number of samples per
			// channel, not the total number of samples.
			//
			// The data is coerced to the number of channels you request according to the
			// channel coercion rules (see below). You must pass in the size of your
			// buffer(s) so that NkVorbisDecoder will not overwrite the end of the buffer.
			// The maximum buffer size needed can be gotten from getInfo(); however,
			// the Vorbis I specification implies an absolute maximum of 4096 samples
			// per channel.

			// Channel coercion rules:
			//    Let M be the number of channels requested, and N the number of channels present,
			//    and Cn be the nth channel; let stereo L be the sum of all L and center channels,
			//    and stereo R be the sum of all R and center channels (channel assignment from the
			//    vorbis spec).
			//        M    N       output
			//        1    k      sum(Ck) for all k
			//        2    *      stereo L, stereo R
			//        k    l      k > l, the first l channels, then 0s
			//        k    l      k <= l, the first k channels
			//    Note that this is not _good_ surround etc. mixing at all! It's just so
			//    you get something useful.

			extern int32 NkVorbisGetSamplesFloatInterleaved(NkVorbisDecoder *f, int32 channels, float32 *buffer,
															int32 numFloats);
			extern int32 NkVorbisGetSamplesFloat(NkVorbisDecoder *f, int32 channels, float32 **buffer,
												 int32 numSamples);
			// gets numSamples samples, not necessarily on a frame boundary--this requires
			// buffering so you have to supply the buffers. DOES NOT APPLY THE COERCION RULES.
			// Returns the number of samples stored per channel; it may be less than requested
			// at the end of the file. If there are no more samples in the file, returns 0.

#ifndef NK_VORBIS_NO_INTEGER_CONVERSION
			extern int32 NkVorbisGetSamplesShortInterleaved(NkVorbisDecoder *f, int32 channels, int16 *buffer,
															int32 numShorts);
			extern int32 NkVorbisGetSamplesShort(NkVorbisDecoder *f, int32 channels, int16 **buffer, int32 numSamples);
#endif
			// gets numSamples samples, not necessarily on a frame boundary--this requires
			// buffering so you have to supply the buffers. Applies the coercion rules above
			// to produce 'channels' channels. Returns the number of samples stored per channel;
			// it may be less than requested at the end of the file. If there are no more
			// samples in the file, returns 0.

#endif

			////////   ERROR CODES

			enum NkVorbisError {
				NK_VorbisError_No_Error,

				NK_VorbisError_Need_More_Data = 1, // not a real error

				NK_VorbisError_Invalid_API_Mixing,	  // can't mix API modes
				NK_VorbisError_Out_Of_Memory,		  // not enough memory
				NK_VorbisError_Feature_Not_Supported, // uses floor 0
				NK_VorbisError_Too_Many_Channels,	  // NK_VORBIS_MAX_CHANNELS is too small
				NK_VorbisError_File_Open_Failure,	  // fopen() failed
				NK_VorbisError_Seek_Without_Length,	  // can't seek in unknown-length file

				NK_VorbisError_Unexpected_EOF = 10, // file is truncated?
				NK_VorbisError_Seek_Invalid,		// seek past EOF

				// decoding errors (corrupt/invalid stream) -- you probably
				// don't care about the exact details of these

				// vorbis errors:
				NK_VorbisError_Invalid_Setup = 20,
				NK_VorbisError_Invalid_Stream,

				// ogg errors:
				NK_VorbisError_Missing_Capture_Pattern = 30,
				NK_VorbisError_Invalid_Stream_Structure_Version,
				NK_VorbisError_Continued_Packet_Flag_Invalid,
				NK_VorbisError_Incorrect_Stream_Serial_Number,
				NK_VorbisError_Invalid_First_Page,
				NK_VorbisError_Bad_Packet_Type,
				NK_VorbisError_Cant_Find_Last_Page,
				NK_VorbisError_Seek_Failed,
				NK_VorbisError_OGG_Skeleton_Not_Supported
			};

			// Le namespace vorbis reste ouvert pendant tout l'impl - ferme a la fin
			// (juste avant le bloc nkentseu::audio Decode wrapper).

#endif // NK_VORBIS_DECODER_HEADER_H
	   //
	   //  HEADER ENDS HERE
	   //
	   //////////////////////////////////////////////////////////////////////////////

#ifndef NK_VORBIS_HEADER_ONLY

// global configuration settings (e.g. set these in the project/makefile),
// or just set them in this file at the top (although ideally the first few
// should be visible when the header file is compiled too, although it's not
// crucial)

// NK_VORBIS_NO_PUSHDATA_API
//     does not compile the code for the various NkVorbis*Pushdata()
//     functions
// #define NK_VORBIS_NO_PUSHDATA_API

// NK_VORBIS_NO_PULLDATA_API
//     does not compile the code for the non-pushdata APIs
// #define NK_VORBIS_NO_PULLDATA_API

// NK_VORBIS_NO_STDIO
//     does not compile the code for the APIs that use FILE *s internally
//     or externally (implied by NK_VORBIS_NO_PULLDATA_API)
// #define NK_VORBIS_NO_STDIO

// NK_VORBIS_NO_INTEGER_CONVERSION
//     does not compile the code for converting audio sample data from
//     float32 to integer (implied by NK_VORBIS_NO_PULLDATA_API)
// #define NK_VORBIS_NO_INTEGER_CONVERSION

// NK_VORBIS_NO_FAST_SCALED_FLOAT
//      does not use a fast float32-to-int32 trick to accelerate float32-to-int32 on
//      most platforms which requires endianness be defined correctly.
// #define NK_VORBIS_NO_FAST_SCALED_FLOAT

// NK_VORBIS_MAX_CHANNELS [number]
//     globally define this to the maximum number of channels you need.
//     The spec does not put a restriction on channels except that
//     the count is stored in a byte, so 255 is the hard limit.
//     Reducing this saves about 16 bytes per value, so using 16 saves
//     (255-16)*16 or around 4KB. Plus anything other memory usage
//     I forgot to account for. Can probably go as low as 8 (7.1 audio),
//     6 (5.1 audio), or 2 (stereo only).
#ifndef NK_VORBIS_MAX_CHANNELS
#define NK_VORBIS_MAX_CHANNELS 16 // enough for anyone?
#endif

// NK_VORBIS_PUSHDATA_CRC_COUNT [number]
//     after a flushPushdata(), NkVorbisDecoder begins scanning for the
//     next valid page, without backtracking. when it finds something
//     that looks like a page, it streams through it and verifies its
//     CRC32. Should that validation fail, it keeps scanning. But it's
//     possible that _while_ streaming through to check the CRC32 of
//     one candidate page, it sees another candidate page. This #define
//     determines how many "overlapping" candidate pages it can search
//     at once. Note that "real" pages are typically ~4KB to ~8KB, whereas
//     garbage pages could be as big as 64KB, but probably average ~16KB.
//     So don't hose ourselves by scanning an apparent 64KB page and
//     missing a ton of real ones in the interim; so minimum of 2
#ifndef NK_VORBIS_PUSHDATA_CRC_COUNT
#define NK_VORBIS_PUSHDATA_CRC_COUNT 4
#endif

// NK_VORBIS_FAST_HUFFMAN_LENGTH [number]
//     sets the log size of the huffman-acceleration table.  Maximum
//     supported value is 24. with larger numbers, more decodings are O(1),
//     but the table size is larger so worse cache missing, so you'll have
//     to probe (and try multiple ogg vorbis files) to find the sweet spot.
#ifndef NK_VORBIS_FAST_HUFFMAN_LENGTH
#define NK_VORBIS_FAST_HUFFMAN_LENGTH 10
#endif

// NK_VORBIS_FAST_BINARY_LENGTH [number]
//     sets the log size of the binary-search acceleration table. this
//     is used in similar fashion to the fast-huffman size to set initial
//     parameters for the binary search

// NK_VORBIS_FAST_HUFFMAN_INT
//     The fast huffman tables are much more efficient if they can be
//     stored as 16-bit results instead of 32-bit results. This restricts
//     the codebooks to having only 65535 possible outcomes, though.
//     (At least, accelerated by the huffman table.)
#ifndef NK_VORBIS_FAST_HUFFMAN_INT
#define NK_VORBIS_FAST_HUFFMAN_SHORT
#endif

			// NK_VORBIS_NO_HUFFMAN_BINARY_SEARCH
			//     If the 'fast huffman' search doesn't succeed, then NkVorbisDecoder falls
			//     back on binary searching for the correct one. This requires storing
			//     extra tables with the huffman codes in sorted order. Defining this
			//     symbol trades off space for speed by forcing a linear search in the
			//     non-fast case, except for "sparse" codebooks.
			// #define NK_VORBIS_NO_HUFFMAN_BINARY_SEARCH

			// NK_VORBIS_DIVIDES_IN_RESIDUE
			//     NkVorbisDecoder precomputes the result of the scalar residue decoding
			//     that would otherwise require a divide per chunk. you can trade off
			//     space for time by defining this symbol.
			// #define NK_VORBIS_DIVIDES_IN_RESIDUE

			// NK_VORBIS_DIVIDES_IN_CODEBOOK
			//     vorbis VQ codebooks can be encoded two ways: with every case explicitly
			//     stored, or with all elements being chosen from a small range of values,
			//     and all values possible in all elements. By default, NkVorbisDecoder expands
			//     this latter kind out to look like the former kind for ease of decoding,
			//     because otherwise an integer divide-per-vector-element is required to
			//     unpack the index. If you define NK_VORBIS_DIVIDES_IN_CODEBOOK, you can
			//     trade off storage for speed.
			// #define NK_VORBIS_DIVIDES_IN_CODEBOOK

#ifdef NK_VORBIS_CODEBOOK_SHORTS
#error "NK_VORBIS_CODEBOOK_SHORTS is no longer supported as it produced incorrect results for some input formats"
#endif

			// NK_VORBIS_DIVIDE_TABLE
			//     this replaces small integer divides in the floor decode loop with
			//     table lookups. made less than 1% difference, so disabled by default.

			// NK_VORBIS_NO_INLINE_DECODE
			//     disables the inlining of the scalar codebook fast-huffman decode.
			//     might save a little codespace; useful for debugging
			// #define NK_VORBIS_NO_INLINE_DECODE

			// NK_VORBIS_NO_DEFER_FLOOR
			//     Normally we only decode the floor without synthesizing the actual
			//     full curve. We can instead synthesize the curve immediately. This
			//     requires more memory and is very likely slower, so I don't think
			//     you'd ever want to do it except for debugging.
			// #define NK_VORBIS_NO_DEFER_FLOOR

			//////////////////////////////////////////////////////////////////////////////

#ifdef NK_VORBIS_NO_PULLDATA_API
#define NK_VORBIS_NO_INTEGER_CONVERSION
#define NK_VORBIS_NO_STDIO
#endif

#if defined(NK_VORBIS_NO_CRT) && !defined(NK_VORBIS_NO_STDIO)
#define NK_VORBIS_NO_STDIO 1
#endif

// ─────────────────────────────────────────────────────────────────────────────
//  Endianness : detection fournie par NKPlatform/NkArchDetect.h.
//  NK_VORBIS_ENDIAN : 0 = little-endian, 1 = big-endian.
// ─────────────────────────────────────────────────────────────────────────────
#if defined(NKENTSEU_ARCH_BIG_ENDIAN)
#define NK_VORBIS_ENDIAN 1
#else
#define NK_VORBIS_ENDIAN 0
#endif

			// Includes systeme : NkTypes/NkMacros/cmath/cstring/cstdio sont fournis via
			// le PCH NKAudio. Aucun besoin de stdio/stdlib/string/assert/math/limits/malloc/alloca
			// car on utilise notre gestionnaire memoire (memory::NkAlloc/NkFree) pour les
			// allocations temporaires et longue duree.

#if NK_VORBIS_MAX_CHANNELS > 256
#error "Value of NK_VORBIS_MAX_CHANNELS outside of allowed range"
#endif

#if NK_VORBIS_FAST_HUFFMAN_LENGTH > 24
#error "Value of NK_VORBIS_FAST_HUFFMAN_LENGTH outside of allowed range"
#endif

#if 0
#include <crtdbg.h>
#define CHECK(f) _CrtIsValidHeapPointer(f->channelBuffers[1])
#else
#define CHECK(f) ((void)0)
#endif

#define MAX_BLOCKSIZE_LOG 13 // from specification
#define MAX_BLOCKSIZE (1 << MAX_BLOCKSIZE_LOG)

			typedef float32 codetype;

			// NKENTSEU_UNUSED est deja fourni par NKCore/NkMacros.h (inclus via PCH).

			// @NOTE
			//
			// Some arrays below are tagged "//varies", which means it's actually
			// a variable-sized piece of data, but rather than malloc I assume it's
			// small enough it's better to just allocate it all together with the
			// main thing
			//
			// Most of the variables are specified with the smallest size I could pack
			// them into. It might give better performance to make them all full-sized
			// integers. It should be safe to freely rearrange the structures or change
			// the sizes larger--nothing relies on silently truncating etc., nor the
			// order of variables.

#define FAST_HUFFMAN_TABLE_SIZE (1 << NK_VORBIS_FAST_HUFFMAN_LENGTH)
#define FAST_HUFFMAN_TABLE_MASK (FAST_HUFFMAN_TABLE_SIZE - 1)

			typedef struct {
					int32 dimensions, entries;
					uint8 *codewordLengths;
					float32 minimumValue;
					float32 deltaValue;
					uint8 valueBits;
					uint8 lookupType;
					uint8 sequenceP;
					uint8 sparse;
					uint32 lookupValues;
					codetype *multiplicands;
					uint32 *codewords;
#ifdef NK_VORBIS_FAST_HUFFMAN_SHORT
					int16 fastHuffman[FAST_HUFFMAN_TABLE_SIZE];
#else
					int32 fastHuffman[FAST_HUFFMAN_TABLE_SIZE];
#endif
					uint32 *sortedCodewords;
					int32 *sortedValues;
					int32 sortedEntries;
			} NkCodebook;

			typedef struct {
					uint8 order;
					uint16 rate;
					uint16 barkMapSize;
					uint8 amplitudeBits;
					uint8 amplitudeOffset;
					uint8 numberOfBooks;
					uint8 bookList[16]; // varies
			} Floor0;

			typedef struct {
					uint8 partitions;
					uint8 partitionClassList[32]; // varies
					uint8 classDimensions[16];	  // varies
					uint8 classSubclasses[16];	  // varies
					uint8 classMasterbooks[16];	  // varies
					int16 subclassBooks[16][8];	  // varies
					uint16 Xlist[31 * 8 + 2];	  // varies
					uint8 sortedOrder[31 * 8 + 2];
					uint8 NkNeighbors[31 * 8 + 2][2];
					uint8 floor1Multiplier;
					uint8 rangebits;
					int32 values;
			} NkFloor1;

			typedef union {
					Floor0 floor0;
					NkFloor1 floor1;
			} NkFloor;

			typedef struct {
					uint32 begin, end;
					uint32 partSize;
					uint8 classifications;
					uint8 classbook;
					uint8 **classdata;
					int16 (*residueBooks)[8];
			} NkResidue;

			typedef struct {
					uint8 magnitude;
					uint8 angle;
					uint8 mux;
			} NkMappingChannel;

			typedef struct {
					uint16 couplingSteps;
					NkMappingChannel *chan;
					uint8 submaps;
					uint8 submapFloor[15];	 // varies
					uint8 submapResidue[15]; // varies
			} NkMapping;

			typedef struct {
					uint8 blockflag;
					uint8 mapping;
					uint16 windowtype;
					uint16 transformtype;
			} NkMode;

			typedef struct {
					uint32 goalCrc;	  // expected crc if match
					int32 bytesLeft;  // bytes left in packet
					uint32 crcSoFar;  // running crc
					int32 bytesDone;  // bytes processed in _current_ chunk
					uint32 sampleLoc; // granule pos encoded in page
			} NkCrcScan;

			typedef struct {
					uint32 pageStart, pageEnd;
					uint32 lastDecodedSample;
			} NkProbedPage;

			struct NkVorbisDecoder {
					// user-accessible info
					uint32 sampleRate;
					int32 channels;

					uint32 setupMemoryRequired;
					uint32 tempMemoryRequired;
					uint32 setupTempMemoryRequired;

					char *vendor;
					int32 commentListLength;
					char **commentList;

					// input config
#ifndef NK_VORBIS_NO_STDIO
					FILE *f;
					uint32 fStart;
					int32 closeOnFree;
#endif

					uint8 *stream;
					uint8 *streamStart;
					uint8 *streamEnd;

					uint32 streamLen;

					uint8 pushMode;

					// the page to seek to when seeking to start, may be zero
					uint32 firstAudioPageOffset;

					// pFirst is the page on which the first audio packet ends
					// (but not necessarily the page on which it starts)
					NkProbedPage pFirst, pLast;

					// memory management
					NkVorbisAllocator alloc;
					int32 setupOffset;
					int32 tempOffset;

					// run-time results
					int32 eof;
					enum NkVorbisError error;

					// user-useful data

					// header info
					int32 blocksize[2];
					int32 blocksize0, blocksize1;
					int32 codebookCount;
					NkCodebook *codebooks;
					int32 floorCount;
					uint16 floorTypes[64]; // varies
					NkFloor *floorConfig;
					int32 residueCount;
					uint16 residueTypes[64]; // varies
					NkResidue *residueConfig;
					int32 mappingCount;
					NkMapping *mapping;
					int32 modeCount;
					NkMode modeConfig[64]; // varies

					uint32 totalSamples;

					// decode buffer
					float32 *channelBuffers[NK_VORBIS_MAX_CHANNELS];
					float32 *outputs[NK_VORBIS_MAX_CHANNELS];

					float32 *previousWindow[NK_VORBIS_MAX_CHANNELS];
					int32 previousLength;

#ifndef NK_VORBIS_NO_DEFER_FLOOR
					int16 *finalY[NK_VORBIS_MAX_CHANNELS];
#else
					float32 *floorBuffers[NK_VORBIS_MAX_CHANNELS];
#endif

					uint32 currentLoc; // sample location of next frame to decode
					int32 currentLocValid;

					// per-blocksize precomputed data

					// twiddle factors
					float32 *A[2], *B[2], *C[2];
					float32 *window[2];
					uint16 *NkBitReverse[2];

					// current page/packet/segment streaming info
					uint32 serial; // stream serial number for verification
					int32 lastPage;
					int32 segmentCount;
					uint8 segments[255];
					uint8 pageFlag;
					uint8 bytesInSeg;
					uint8 firstDecode;
					int32 nextSeg;
					int32 lastSeg;		// flag that we're on the last segment
					int32 lastSegWhich; // what was the segment number of the last seg?
					uint32 acc;
					int32 validBits;
					int32 packetBytes;
					int32 endSegWithKnownLoc;
					uint32 knownLocForPacket;
					int32 discardSamplesDeferred;
					uint32 samplesOutput;

					// push mode scanning
					int32 pageCrcTests; // only in pushMode: number of tests active; -1 if not searching
#ifndef NK_VORBIS_NO_PUSHDATA_API
					NkCrcScan scan[NK_VORBIS_PUSHDATA_CRC_COUNT];
#endif

					// sample-access
					int32 channelBufferStart;
					int32 channelBufferEnd;
			};

#if defined(NK_VORBIS_NO_PUSHDATA_API)
#define IS_PUSH_MODE(f) false
#elif defined(NK_VORBIS_NO_PULLDATA_API)
#define IS_PUSH_MODE(f) true
#else
#define IS_PUSH_MODE(f) ((f)->pushMode)
#endif

			typedef struct NkVorbisDecoder NkVorbisDecoder;

			static int32 error(NkVorbisDecoder *f, enum NkVorbisError e) {
				f->error = e;
				if (!f->eof && e != NK_VorbisError_Need_More_Data) {
					f->error = e; // breakpoint for debugging
				}
				return 0;
			}

			// these functions are used for allocating temporary memory
			// while decoding. if you can afford the stack space, use
			// alloca(); otherwise, provide a temp buffer and it will
			// allocate out of those.

#define arraySizeRequired(count, size) (count * (sizeof(void *) + (size)))

// tempAlloc/tempFree : utilisent toujours NkSetupTempMalloc/NkSetupTempFree
// qui delegent a memory::NkAlloc/NkFree (notre gestionnaire memoire Nkentseu).
// Plus de besoin de alloca() stack.
#define tempAlloc(f, size) NkSetupTempMalloc(f, size)
#define tempFree(f, p) NkSetupTempFree(f, p, 0)
#define tempAllocSave(f) ((f)->tempOffset)
#define tempAllocRestore(f, p) ((f)->tempOffset = (p))

#define tempBlockArray(f, count, size) makeBlockArray(tempAlloc(f, arraySizeRequired(count, size)), count, size)

			// given a sufficiently large block of memory, make an array of pointers to subblocks of it
			static void *makeBlockArray(void *mem, int32 count, int32 size) {
				int32 i;
				void **p = (void **)mem;
				char *q = (char *)(p + count);
				for (i = 0; i < count; ++i) {
					p[i] = q;
					q += size;
				}
				return p;
			}

			static void *NkSetupMalloc(NkVorbisDecoder *f, int32 sz) {
				sz = (sz + 7) & ~7; // round up to nearest 8 for alignment of future allocs.
				f->setupMemoryRequired += sz;
				if (f->alloc.allocBuffer) {
					void *p = (char *)f->alloc.allocBuffer + f->setupOffset;
					if (f->setupOffset + sz > f->tempOffset)
						return NULL;
					f->setupOffset += sz;
					return p;
				}
				return sz ? ::nkentseu::memory::NkAlloc(::nkentseu::usize(sz), nullptr, 8) : nullptr;
			}

			static void NkSetupFree(NkVorbisDecoder *f, void *p) {
				if (f->alloc.allocBuffer)
					return; // do nothing; setup mem is a stack
				::nkentseu::memory::NkFree(p, nullptr);
			}

			static void *NkSetupTempMalloc(NkVorbisDecoder *f, int32 sz) {
				sz = (sz + 7) & ~7; // round up to nearest 8 for alignment of future allocs.
				if (f->alloc.allocBuffer) {
					if (f->tempOffset - sz < f->setupOffset)
						return NULL;
					f->tempOffset -= sz;
					return (char *)f->alloc.allocBuffer + f->tempOffset;
				}
				return ::nkentseu::memory::NkAlloc(::nkentseu::usize(sz), nullptr, 8);
			}

			static void NkSetupTempFree(NkVorbisDecoder *f, void *p, int32 sz) {
				if (f->alloc.allocBuffer) {
					f->tempOffset += (sz + 7) & ~7;
					return;
				}
				::nkentseu::memory::NkFree(p, nullptr);
			}

#define CRC32_POLY 0x04c11db7 // from spec

			static uint32 crcTable[256];

			static void NkCrc32Init(void) {
				int32 i, j;
				uint32 s;
				for (i = 0; i < 256; i++) {
					for (s = (uint32)i << 24, j = 0; j < 8; ++j)
						s = (s << 1) ^ (s >= (1U << 31) ? CRC32_POLY : 0);
					crcTable[i] = s;
				}
			}

			static NKENTSEU_FORCE_INLINE uint32 crc32Update(uint32 crc, uint8 byte) {
				return (crc << 8) ^ crcTable[byte ^ (crc >> 24)];
			}

			// used in setup, and for huffman that doesn't go fast path
			static uint32 NkBitReverse(uint32 n) {
				n = ((n & 0xAAAAAAAA) >> 1) | ((n & 0x55555555) << 1);
				n = ((n & 0xCCCCCCCC) >> 2) | ((n & 0x33333333) << 2);
				n = ((n & 0xF0F0F0F0) >> 4) | ((n & 0x0F0F0F0F) << 4);
				n = ((n & 0xFF00FF00) >> 8) | ((n & 0x00FF00FF) << 8);
				return (n >> 16) | (n << 16);
			}

			static float32 NkSquare(float32 x) {
				return x * x;
			}

			// this is a weird definition of log2() for which log2(1) = 1, log2(2) = 2, log2(4) = 3
			// as required by the specification. fast(?) implementation
			// @OPTIMIZE: called multiple times per-packet with "constants"; move to setup
			static int32 NkIlog(int32 n) {
				static signed char log24[16] = {0, 1, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4};

				if (n < 0)
					return 0; // signed n returns 0

				// 2 compares if n < 16, 3 compares otherwise (4 if signed or n > 1<<29)
				if (n < (1 << 14))
					if (n < (1 << 4))
						return 0 + log24[n];
					else if (n < (1 << 9))
						return 5 + log24[n >> 5];
					else
						return 10 + log24[n >> 10];
				else if (n < (1 << 24))
					if (n < (1 << 19))
						return 15 + log24[n >> 15];
					else
						return 20 + log24[n >> 20];
				else if (n < (1 << 29))
					return 25 + log24[n >> 25];
				else
					return 30 + log24[n >> 30];
			}

#ifndef M_PI
#define M_PI 3.14159265358979323846264f // from CRC
#endif

// code length assigned to a value with no huffman encoding
#define NO_CODE 255

			/////////////////////// LEAF SETUP FUNCTIONS //////////////////////////
			//
			// these functions are only called at setup, and only a few times
			// per file

			static float32 NkFloat32Unpack(uint32 x) {
				// from the specification
				uint32 mantissa = x & 0x1fffff;
				uint32 sign = x & 0x80000000;
				uint32 exp = (x & 0x7fe00000) >> 21;
				float64 res = sign ? -(float64)mantissa : (float64)mantissa;
				return (float32)ldexp((float32)res, (int32)exp - 788);
			}

			// zlib & jpeg huffman tables assume that the output symbols
			// can either be arbitrarily arranged, or have monotonically
			// increasing frequencies--they rely on the lengths being sorted;
			// this makes for a very simple generation algorithm.
			// vorbis allows a huffman table with non-sorted lengths. This
			// requires a more sophisticated construction, since symbols in
			// order do not map to huffman codes "in order".
			static void NkAddEntry(NkCodebook *c, uint32 huffCode, int32 symbol, int32 count, int32 len,
								   uint32 *values) {
				if (!c->sparse) {
					c->codewords[symbol] = huffCode;
				} else {
					c->codewords[count] = huffCode;
					c->codewordLengths[count] = len;
					values[count] = symbol;
				}
			}

			static int32 NkComputeCodewords(NkCodebook *c, uint8 *len, int32 n, uint32 *values) {
				int32 i, k, m = 0;
				uint32 available[32];

				memset(available, 0, sizeof(available));
				// find the first entry
				for (k = 0; k < n; ++k)
					if (len[k] < NO_CODE)
						break;
				if (k == n) {
					assert(c->sortedEntries == 0);
					return true;
				}
				assert(len[k] < 32); // no error return required, code reading lens checks this
				// add to the list
				NkAddEntry(c, 0, k, m++, len[k], values);
				// add all available leaves
				for (i = 1; i <= len[k]; ++i)
					available[i] = 1U << (32 - i);
				// note that the above code treats the first case specially,
				// but it's really the same as the following code, so they
				// could probably be combined (except the initial code is 0,
				// and I use 0 in available[] to mean 'empty')
				for (i = k + 1; i < n; ++i) {
					uint32 res;
					int32 z = len[i], y;
					if (z == NO_CODE)
						continue;
					assert(z < 32); // no error return required, code reading lens checks this
					// find lowest available leaf (should always be earliest,
					// which is what the specification calls for)
					// note that this property, and the fact we can never have
					// more than one free leaf at a given level, isn't totally
					// trivial to prove, but it seems true and the assert never
					// fires, so!
					while (z > 0 && !available[z])
						--z;
					if (z == 0) {
						return false;
					}
					res = available[z];
					available[z] = 0;
					NkAddEntry(c, NkBitReverse(res), i, m++, len[i], values);
					// propagate availability up the tree
					if (z != len[i]) {
						for (y = len[i]; y > z; --y) {
							assert(available[y] == 0);
							available[y] = res + (1 << (32 - y));
						}
					}
				}
				return true;
			}

			// accelerated huffman table allows fast O(1) match of all symbols
			// of length <= NK_VORBIS_FAST_HUFFMAN_LENGTH
			static void NkComputeAcceleratedHuffman(NkCodebook *c) {
				int32 i, len;
				for (i = 0; i < FAST_HUFFMAN_TABLE_SIZE; ++i)
					c->fastHuffman[i] = -1;

				len = c->sparse ? c->sortedEntries : c->entries;
#ifdef NK_VORBIS_FAST_HUFFMAN_SHORT
				if (len > 32767)
					len = 32767; // largest possible value we can encode!
#endif
				for (i = 0; i < len; ++i) {
					if (c->codewordLengths[i] <= NK_VORBIS_FAST_HUFFMAN_LENGTH) {
						uint32 z = c->sparse ? NkBitReverse(c->sortedCodewords[i]) : c->codewords[i];
						// set table entries for all bit combinations in the higher bits
						while (z < FAST_HUFFMAN_TABLE_SIZE) {
							c->fastHuffman[z] = i;
							z += 1 << c->codewordLengths[i];
						}
					}
				}
			}

// Calling convention __cdecl requis par MSVC pour les callbacks qsort/etc.
#ifdef NKENTSEU_COMPILER_MSVC
#define NKV_CDECL __cdecl
#else
#define NKV_CDECL
#endif

			static int32 NKV_CDECL NkUint32Compare(const void *p, const void *q) {
				uint32 x = *(uint32 *)p;
				uint32 y = *(uint32 *)q;
				return x < y ? -1 : x > y;
			}

			static int32 NkIncludeInSort(NkCodebook *c, uint8 len) {
				if (c->sparse) {
					assert(len != NO_CODE);
					return true;
				}
				if (len == NO_CODE)
					return false;
				if (len > NK_VORBIS_FAST_HUFFMAN_LENGTH)
					return true;
				return false;
			}

			// if the fast table above doesn't work, we want to binary
			// search them... need to reverse the bits
			static void NkComputeSortedHuffman(NkCodebook *c, uint8 *lengths, uint32 *values) {
				int32 i, len;
				// build a list of all the entries
				// OPTIMIZATION: don't include the int16 ones, since they'll be caught by FAST_HUFFMAN.
				// this is kind of a frivolous optimization--I don't see any performance improvement,
				// but it's like 4 extra lines of code, so.
				if (!c->sparse) {
					int32 k = 0;
					for (i = 0; i < c->entries; ++i)
						if (NkIncludeInSort(c, lengths[i]))
							c->sortedCodewords[k++] = NkBitReverse(c->codewords[i]);
					assert(k == c->sortedEntries);
				} else {
					for (i = 0; i < c->sortedEntries; ++i)
						c->sortedCodewords[i] = NkBitReverse(c->codewords[i]);
				}

				qsort(c->sortedCodewords, c->sortedEntries, sizeof(c->sortedCodewords[0]), NkUint32Compare);
				c->sortedCodewords[c->sortedEntries] = 0xffffffff;

				len = c->sparse ? c->sortedEntries : c->entries;
				// now we need to indicate how they correspond; we could either
				//   #1: sort a different data structure that says who they correspond to
				//   #2: for each sorted entry, search the original list to find who corresponds
				//   #3: for each original entry, find the sorted entry
				// #1 requires extra storage, #2 is slow, #3 can use binary search!
				for (i = 0; i < len; ++i) {
					int32 huffLen = c->sparse ? lengths[values[i]] : lengths[i];
					if (NkIncludeInSort(c, huffLen)) {
						uint32 code = NkBitReverse(c->codewords[i]);
						int32 x = 0, n = c->sortedEntries;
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
						assert(c->sortedCodewords[x] == code);
						if (c->sparse) {
							c->sortedValues[x] = values[i];
							c->codewordLengths[x] = huffLen;
						} else {
							c->sortedValues[x] = i;
						}
					}
				}
			}

			// only run while parsing the header (3 times)
			static int32 NkVorbisValidate(uint8 *data) {
				static uint8 vorbis[6] = {'v', 'o', 'r', 'b', 'i', 's'};
				return memcmp(data, vorbis, 6) == 0;
			}

			// called from setup only, once per code book
			// (formula implied by specification)
			static int32 NkLookup1Values(int32 entries, int32 dim) {
				int32 r = (int32)floor(exp((float32)log((float32)entries) / dim));
				if ((int32)floor(pow((float32)r + 1, dim)) <= entries) // (int32) cast for MinGW warning;
					++r;											   // floor() to avoid _ftol() when non-CRT
				if (pow((float32)r + 1, dim) <= entries)
					return -1;
				if ((int32)floor(pow((float32)r, dim)) > entries)
					return -1;
				return r;
			}

			// called twice per file
			static void NkComputeTwiddleFactors(int32 n, float32 *A, float32 *B, float32 *C) {
				int32 n4 = n >> 2, n8 = n >> 3;
				int32 k, k2;

				for (k = k2 = 0; k < n4; ++k, k2 += 2) {
					A[k2] = (float32)cos(4 * k * M_PI / n);
					A[k2 + 1] = (float32)-sin(4 * k * M_PI / n);
					B[k2] = (float32)cos((k2 + 1) * M_PI / n / 2) * 0.5f;
					B[k2 + 1] = (float32)sin((k2 + 1) * M_PI / n / 2) * 0.5f;
				}
				for (k = k2 = 0; k < n8; ++k, k2 += 2) {
					C[k2] = (float32)cos(2 * (k2 + 1) * M_PI / n);
					C[k2 + 1] = (float32)-sin(2 * (k2 + 1) * M_PI / n);
				}
			}

			static void NkComputeWindow(int32 n, float32 *window) {
				int32 n2 = n >> 1, i;
				for (i = 0; i < n2; ++i)
					window[i] = (float32)sin(0.5 * M_PI * NkSquare((float32)sin((i - 0 + 0.5) / n2 * 0.5 * M_PI)));
			}

			static void NkComputeBitreverse(int32 n, uint16 *rev) {
				int32 ld = NkIlog(n) - 1; // NkIlog is off-by-one from normal definitions
				int32 i, n8 = n >> 3;
				for (i = 0; i < n8; ++i)
					rev[i] = (NkBitReverse(i) >> (32 - ld + 3)) << 2;
			}

			static int32 NkInitBlocksize(NkVorbisDecoder *f, int32 b, int32 n) {
				int32 n2 = n >> 1, n4 = n >> 2, n8 = n >> 3;
				f->A[b] = (float32 *)NkSetupMalloc(f, sizeof(float32) * n2);
				f->B[b] = (float32 *)NkSetupMalloc(f, sizeof(float32) * n2);
				f->C[b] = (float32 *)NkSetupMalloc(f, sizeof(float32) * n4);
				if (!f->A[b] || !f->B[b] || !f->C[b])
					return error(f, NK_VorbisError_Out_Of_Memory);
				NkComputeTwiddleFactors(n, f->A[b], f->B[b], f->C[b]);
				f->window[b] = (float32 *)NkSetupMalloc(f, sizeof(float32) * n2);
				if (!f->window[b])
					return error(f, NK_VorbisError_Out_Of_Memory);
				NkComputeWindow(n, f->window[b]);
				f->NkBitReverse[b] = (uint16 *)NkSetupMalloc(f, sizeof(uint16) * n8);
				if (!f->NkBitReverse[b])
					return error(f, NK_VorbisError_Out_Of_Memory);
				NkComputeBitreverse(n, f->NkBitReverse[b]);
				return true;
			}

			static void NkNeighbors(uint16 *x, int32 n, int32 *plow, int32 *phigh) {
				int32 low = -1;
				int32 high = 65536;
				int32 i;
				for (i = 0; i < n; ++i) {
					if (x[i] > low && x[i] < x[n]) {
						*plow = i;
						low = x[i];
					}
					if (x[i] < high && x[i] > x[n]) {
						*phigh = i;
						high = x[i];
					}
				}
			}

			// this has been repurposed so y is now the original index instead of y
			typedef struct {
					uint16 x, id;
			} NkVorbisFloorOrdering;

			static int32 NKV_CDECL NkPointCompare(const void *p, const void *q) {
				NkVorbisFloorOrdering *a = (NkVorbisFloorOrdering *)p;
				NkVorbisFloorOrdering *b = (NkVorbisFloorOrdering *)q;
				return a->x < b->x ? -1 : a->x > b->x;
			}

			//
			/////////////////////// END LEAF SETUP FUNCTIONS //////////////////////////

#include "NKAudio/Codecs/OGG/NkOGGVorbisCodecBitstream.inl"    // pages Ogg, paquets, bits, décodage de Huffman
#include "NKAudio/Codecs/OGG/NkOGGVorbisCodecFloorResidue.inl" // points et droites du plancher, résidus
#include "NKAudio/Codecs/OGG/NkOGGVorbisCodecMdct.inl"         // MDCT inverse
#include "NKAudio/Codecs/OGG/NkOGGVorbisCodecDecode.inl"       // paquets audio, en-têtes Vorbis (NkStartDecoder)
#include "NKAudio/Codecs/OGG/NkOGGVorbisCodecApi.inl"          // ouverture, flux poussé, recherche, trames, conversions

			/* Version history
	1.17    - 2019-07-08 - fix CVE-2019-13217, -13218, -13219, -13220, -13221, -13222, -13223
						   found with Mayhem by ForAllSecure
	1.16    - 2019-03-04 - fix warnings
	1.15    - 2019-02-07 - explicit failure if Ogg Skeleton data is found
	1.14    - 2018-02-11 - delete bogus dealloca usage
	1.13    - 2018-01-29 - fix truncation of last frame (hopefully)
	1.12    - 2017-11-21 - limit residue begin/end to blocksize/2 to avoid large temp allocs in bad/corrupt files
	1.11    - 2017-07-23 - fix MinGW compilation
	1.10    - 2017-03-03 - more robust seeking; fix negative NkIlog(); clear error in openMemory
	1.09    - 2016-04-04 - back out 'avoid discarding last frame' fix from previous version
	1.08    - 2016-04-02 - fixed multiple warnings; fix setup memory leaks;
						   avoid discarding last frame of audio data
	1.07    - 2015-01-16 - fixed some warnings, fix mingw, const-correct API
						   some more crash fixes when out of memory or with corrupt files
	1.06    - 2015-08-31 - full, correct support for seeking API (Dougall Johnson)
						   some crash fixes when out of memory or with corrupt files
	1.05    - 2015-04-19 - don't define NKENTSEU_FORCE_INLINE if it's redundant
	1.04    - 2014-08-27 - fix missing const-correct case in API
	1.03    - 2014-08-07 - Warning fixes
	1.02    - 2014-07-09 - Declare qsort compare function _cdecl on windows
	1.01    - 2014-06-18 - fix NkVorbisGetSamplesFloat
	1.0     - 2014-05-26 - fix memory leaks; fix warnings; fix bugs in multichannel
						   (API change) report sample rate for decode-full-file funcs
	0.99996 - bracket #include <malloc.h> for macintosh compilation by Laurent Gomila
	0.99995 - use union instead of pointer-cast for fast-float32-to-int32 to avoid alias-optimization problem
	0.99994 - change fast-float32-to-int32 to work in single-precision FPU mode, remove endian-dependence
	0.99993 - remove assert that fired on legal files with empty tables
	0.99992 - rewind-to-start
	0.99991 - bugfix to NkVorbisGetSamplesShort by Bernhard Wodo
	0.9999 - (should have been 0.99990) fix no-CRT support, compiling as C++
	0.9998 - add a full-decode function with a memory source
	0.9997 - fix a bug in the read-from-FILE case in 0.9996 addition
	0.9996 - query length of vorbis stream in samples/seconds
	0.9995 - bugfix to another optimization that only happened in certain files
	0.9994 - bugfix to one of the optimizations that caused significant (but inaudible?) errors
	0.9993 - performance improvements; runs in 99% to 104% of time of reference implementation
	0.9992 - performance improvement of IMDCT; now performs close to reference implementation
	0.9991 - performance improvement of IMDCT
	0.999 - (should have been 0.9990) performance improvement of IMDCT
	0.998 - no-CRT support from Casey Muratori
	0.997 - bugfixes for bugs found by Terje Mathisen
	0.996 - bugfix: fast-huffman decode initialized incorrectly for sparse codebooks; fixing gives 10% speedup - found
   by Terje Mathisen 0.995 - bugfix: fix to 'effective' overrun detection - found by Terje Mathisen 0.994 - bugfix:
   garbage decode on final VQ symbol of a non-multiple - found by Terje Mathisen 0.993 - bugfix: pushdata API required 1
   extra byte for empty page (failed to consume final page if empty) - found by Terje Mathisen 0.992 - fixes for MinGW
   warning 0.991 - turn fast-float32-conversion on by default 0.990 - fix push-mode seek recovery if you seek into the
   headers 0.98b - fix to bad release of 0.98 0.98 - fix push-mode seek recovery; robustify float32-to-int32 and support
   non-fast mode 0.97 - builds under c++ (typecasting, don't use 'class' keyword) 0.96 - somehow MY 0.95 was right, but
   the web one was wrong, so here's my 0.95 rereleased as 0.96, fixes a typo in the clamping code 0.95 - clamping code
   for 16-bit functions 0.94 - not publically released 0.93 - fixed all-zero-floor case (was decoding garbage) 0.92 -
   fixed a memory leak 0.91 - conditional compiles to omit parts of the API and the infrastructure to support them:
   NK_VORBIS_NO_PULLDATA_API, NK_VORBIS_NO_PUSHDATA_API, NK_VORBIS_NO_STDIO, NK_VORBIS_NO_INTEGER_CONVERSION 0.90 -
   first public release
*/

#endif // NK_VORBIS_HEADER_ONLY

		} // namespace vorbis
	} // namespace audio
} // namespace nkentseu

// ═════════════════════════════════════════════════════════════════════════════
//  Fin de l'implementation interne. Le wrapper public NkOGGVorbisCodec::Decode
//  ci-dessous est l'API consommee par NKAudio (cf. NkOGGVorbisCodec.h).
// ═════════════════════════════════════════════════════════════════════════════

namespace nkentseu {
	namespace audio {

		// ════════════════════════════════════════════════════════════════════
		//  Decode : wrapper vorbis -> NkAudioSample Nkentseu.
		//
		//  Flow :
		//   1. NkVorbisOpenMemory(data, size) -> handle
		//   2. NkVorbisGetInfo(handle) -> channels, sampleRate
		//   3. Allouer PCM dynamic (croit a la volee si pas assez)
		//   4. Boucle NkVorbisGetSamplesFloatInterleaved jusqu'a 0 frames
		//   5. NkVorbisClose(handle)
		//   6. Retourner NkAudioSample avec data pointe sur le buffer alloue
		//
		//  L'NkAudioSample retourne possede la memoire (sera libere via
		//  NkAudioLoader::Free qui appelle memory::NkFree).
		// ════════════════════════════════════════════════════════════════════

		NkAudioSample NkOGGVorbisCodec::Decode(const uint8 *data, usize size, memory::NkAllocator *allocator) noexcept {
			NkAudioSample empty{};
			if (!data || size < 27) {
				logger.Error("[OGG] Decode : donnees invalides (taille {0}).", (int32)size);
				return empty;
			}

			int32 err = 0;
			vorbis::NkVorbisDecoder *vb = vorbis::NkVorbisOpenMemory(data, int32(size), &err, nullptr);
			if (!vb) {
				logger.Error("[OGG] NkVorbisOpenMemory echoue (err={0}).", err);
				return empty;
			}

			vorbis::NkVorbisInfo info = vorbis::NkVorbisGetInfo(vb);
			int32 channels = info.channels;
			int32 sampleRate = int32(info.sampleRate);
			if (channels <= 0 || channels > 8 || sampleRate <= 0) {
				vorbis::NkVorbisClose(vb);
				logger.Error("[OGG] Info invalide : ch={0}, sr={1}.", channels, sampleRate);
				return empty;
			}

			// Allocation initiale : 256K floats (1 MB pour stereo = ~5.9s)
			usize cap = 256 * 1024;
			usize len = 0;
			float32 *pcm = static_cast<float32 *>(memory::NkAlloc(cap * sizeof(float32), allocator, sizeof(float32)));
			if (!pcm) {
				vorbis::NkVorbisClose(vb);
				logger.Error("[OGG] Alloc PCM initiale echoue.");
				return empty;
			}

			const int32 chunkFloats = 4096 * channels;
			for (;;) {
				if (len + usize(chunkFloats) > cap) {
					usize newCap = cap * 2;
					while (len + usize(chunkFloats) > newCap)
						newCap *= 2;
					float32 *newPcm =
						static_cast<float32 *>(memory::NkAlloc(newCap * sizeof(float32), allocator, sizeof(float32)));
					if (!newPcm) {
						memory::NkFree(pcm, allocator);
						vorbis::NkVorbisClose(vb);
						logger.Error("[OGG] Realloc PCM echoue.");
						return empty;
					}
					::memcpy(newPcm, pcm, len * sizeof(float32));
					memory::NkFree(pcm, allocator);
					pcm = newPcm;
					cap = newCap;
				}
				int32 n = vorbis::NkVorbisGetSamplesFloatInterleaved(vb, channels, pcm + len, chunkFloats);
				if (n == 0)
					break;
				len += usize(n) * usize(channels);
			}

			vorbis::NkVorbisClose(vb);

			NkAudioSample s{};
			s.data = pcm;
			s.frameCount = len / usize(channels);
			s.channels = channels;
			s.sampleRate = sampleRate;
			logger.Info("[OGG] Decode OK : {0} frames, {1} ch, {2} Hz "
						"(duree {3:.2}s).",
						(int32)s.frameCount, s.channels, s.sampleRate, float64(s.frameCount) / float64(s.sampleRate));
			return s;
		}

	} // namespace audio
} // namespace nkentseu
